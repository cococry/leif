mod scene;
use gpui::{
    AnyElement, App, Bounds, Context, Pixels, ScrollHandle, Size, Window, WindowBounds,
    WindowOptions, div, point, prelude::*, px, rgba, size,
};
use std::ffi::{CStr, c_char};
use std::time::Instant;

const SCROLL_TEXT: u32 = 2;
const VIEWPORT: Size<Pixels> = size(px(1280.), px(720.));

#[repr(C)]
struct Node {
    label: *const c_char,
    kind: u32,
    width: u32,
    height: u32,
    color: u32,
    end: u32,
    scroll_id: u32,
    offset: u32,
    content_height: u32,
}

unsafe extern "C" {
    fn scrolling_layout(frame: u32) -> *const Node;
    fn gpui_timer_start(frames: u32) -> bool;
    fn gpui_timer_collect(ns: *mut f64) -> u32;
}

fn cpu_ns(clock: libc::clockid_t) -> u64 {
    let mut time = libc::timespec {
        tv_sec: 0,
        tv_nsec: 0,
    };
    assert_eq!(unsafe { libc::clock_gettime(clock, &mut time) }, 0);
    time.tv_sec as u64 * 1_000_000_000 + time.tv_nsec as u64
}

#[derive(Default)]
struct Benchmark {
    scene: scene::Scene,
    process_start: u64,
    warmup: u32,
    frames: u32,
    frame: u32,
    start: Option<(Instant, u64)>,
    cpu_ns: u64,
    wall_ms: f64,
    handles: Vec<ScrollHandle>,
}

impl Benchmark {
    fn node(&mut self, nodes: &[Node], index: usize) -> AnyElement {
        let n = &nodes[index];
        let width = px(n.width as f32);
        let height = n.height as f32;
        let mut element = div().flex().flex_none().w(width).h(px(height));
        if !n.label.is_null() {
            let label = unsafe { CStr::from_ptr(n.label) }.to_str().unwrap();
            element = element.items_center().child(label);
            if n.kind == SCROLL_TEXT {
                return element
                    .pl(px(16.))
                    .text_color(rgba(n.color))
                    .into_any_element();
            }

            return element
                .id(index)
                .justify_center()
                .mx(px(4.))
                .rounded(px(6.))
                .bg(rgba(n.color))
                .on_click(|_, _, _| {})
                .into_any_element();
        }

        let mut child = index + 1;
        while child < n.end as usize {
            element = element.child(self.node(nodes, child));
            child = nodes[child].end as usize;
        }

        if n.scroll_id == 0 {
            return element.justify_center().items_center().into_any_element();
        }

        let handle = &self.handles[n.scroll_id as usize - 1];
        handle.set_offset(point(px(0.), px(-(n.offset as f32))));
        let view = element
            .id(index)
            .flex_col()
            .bg(rgba(n.color))
            .overflow_y_scroll()
            .track_scroll(handle);

        let thumb = (height * height / n.content_height as f32).max(12.);
        let top = (height - thumb) * n.offset as f32 / (n.content_height - n.height) as f32;
        div()
            .relative()
            .flex_none()
            .w(width)
            .h(px(height))
            .when(index != 0, |outer| outer.mx(px(6.)))
            .child(view)
            .child(
                div()
                    .absolute()
                    .right_0()
                    .top(px(top))
                    .w(px(8.))
                    .h(px(thumb))
                    .bg(rgba(0xd3d3d3ff)),
            )
            .into_any_element()
    }

    fn schedule(window: &Window, cx: &Context<Self>) {
        let view = cx.entity();
        window.on_next_frame(move |window, cx| {
            let state = view.read(cx);
            if state.frame == 0 && state.scene.aligned {
                let event = gpui::MouseMoveEvent {
                    position: point(px(640.), px(360.)),
                    modifiers: Default::default(),
                    pressed_button: None,
                };
                window.dispatch_event(gpui::PlatformInput::MouseMove(event), cx);
            }

            view.update(cx, |this, cx| {
                if this.frame == this.warmup {
                    if !unsafe { gpui_timer_start(this.frames) } {
                        eprintln!("GPUI could not initialize GPU timing on the requested backend");
                        std::process::exit(1);
                    }

                    this.process_start = cpu_ns(libc::CLOCK_PROCESS_CPUTIME_ID);
                }

                this.start = Some((Instant::now(), cpu_ns(libc::CLOCK_THREAD_CPUTIME_ID)));
                cx.notify();
            });
        });
    }

    fn finish(&mut self, cx: &mut Context<Self>) {
        let (wall, cpu) = self.start.take().unwrap();
        if self.frame >= self.warmup {
            self.cpu_ns += cpu_ns(libc::CLOCK_THREAD_CPUTIME_ID) - cpu;
            self.wall_ms += wall.elapsed().as_secs_f64() * 1000.;
        }

        self.frame += 1;
        if self.frame == self.frames + self.warmup {
            let process = cpu_ns(libc::CLOCK_PROCESS_CPUTIME_ID) - self.process_start;
            let mut gpu_ns = 0.;
            let samples = unsafe { gpui_timer_collect(&mut gpu_ns) };
            if samples != self.frames || gpu_ns <= 0. {
                eprintln!("GPUI GPU timing or presentation count mismatch");
                std::process::exit(1);
            }

            println!(
                "GPUI 1280 720 {} {} {} {} {} {process}",
                self.frames, self.cpu_ns, self.wall_ms, samples, gpu_ns
            );
            cx.quit();
        }
    }
}

impl Render for Benchmark {
    fn render(&mut self, window: &mut Window, cx: &mut Context<Self>) -> impl IntoElement {
        if self.start.is_none() {
            return div();
        }

        let viewport = window.viewport_size();
        let scale = window.scale_factor();
        if viewport != VIEWPORT || scale != 1. {
            eprintln!(
                "GPUI needs 1280x720 at 1x, got {viewport:?} at {scale}x. \
                 Use 100% display scaling and allow a floating 1280x720 window."
            );
            std::process::exit(1);
        }

        let root = if self.scene.scrolling {
            let nodes = unsafe {
                let ptr = scrolling_layout(self.frame);
                std::slice::from_raw_parts(ptr, (*ptr).end as usize)
            };
            if self.handles.is_empty() {
                self.handles.resize_with(
                    nodes.iter().filter(|n| n.scroll_id != 0).count(),
                    ScrollHandle::new,
                );
            }

            self.node(nodes, 0)
        } else {
            self.scene.render(self.frame)
        };
        let view = cx.entity();
        cx.defer(move |cx| view.update(cx, |this, cx| this.finish(cx)));
        if self.frame + 1 < self.frames + self.warmup {
            Self::schedule(window, cx);
        }

        div()
            .size_full()
            .when(!self.scene.scrolling, |root| root.bg(rgba(0x181818ff)))
            .font_family("Iosevka Nerd Font")
            .text_size(px(16.))
            .line_height(px(22.))
            .text_color(rgba(0xffffffff))
            .whitespace_nowrap()
            .child(root)
    }
}

fn main() {
    let mut args = std::env::args().skip(1);
    let scene = scene::Scene::new(&args.next().unwrap());
    let frames = args.next().unwrap().parse().unwrap();
    let warmup = args.next().unwrap().parse().unwrap();
    let font = std::fs::read(args.next().unwrap()).unwrap();

    gpui_platform::application().run(move |cx: &mut App| {
        cx.text_system().add_fonts(vec![font.into()]).unwrap();
        let bounds = Bounds::centered_at(Bounds::maximized(None, cx).center(), VIEWPORT);
        let options = WindowOptions {
            kind: gpui::WindowKind::Dialog,
            window_bounds: Some(WindowBounds::Windowed(bounds)),
            window_min_size: Some(VIEWPORT),
            titlebar: None,
            is_resizable: false,
            ..Default::default()
        };
        let opening = cx.open_window(options, move |window, cx| {
            let gpu = window
                .gpu_specs()
                .expect("missing GPUI adapter information");
            if gpu.is_software_emulated {
                eprintln!("GPUI selected software rendering on {}", gpu.device_name);
                std::process::exit(1);
            }

            if let Ok(expected) = std::env::var("LEIF_BENCH_GPU")
                && gpu.device_name != expected
            {
                eprintln!("GPU mismatch: Leif {expected}, GPUI {}", gpu.device_name);
                std::process::exit(1);
            }

            window.set_window_title("GPUI profiling");
            cx.new(|cx| {
                Benchmark::schedule(window, cx);
                Benchmark {
                    scene,
                    frames,
                    warmup,
                    ..Default::default()
                }
            })
        });
        cx.spawn(async move |_| {
            opening
                .await
                .expect("could not open the GPUI benchmark window");
        })
        .detach();
        cx.activate(true);
    });
}
