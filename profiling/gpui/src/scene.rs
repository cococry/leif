use gpui::{AnyElement, div, prelude::*, px, rgba};
use std::ffi::{CStr, c_char};

#[derive(Clone, Copy)]
#[repr(C)]
struct Node {
    label: *const c_char,
    end: u32,
    button_id: u32,
    animation_id: u32,
    font_size: u32,
    column: u32,
    center: u32,
    wrap: u32,
    clip: u32,
    style: Style,
}

#[derive(Clone, Copy, PartialEq)]
#[repr(C)]
struct Style {
    color: u32,
    text_color: u32,
    width: f32,
    height: f32,
    radius: f32,
    ml: f32,
    mr: f32,
    mt: f32,
    mb: f32,
    pl: f32,
    pr: f32,
    pt: f32,
    pb: f32,
}

unsafe extern "C" {
    fn scene_index(name: *const c_char) -> i32;
    fn scene_layout(kind: u32, frame: u32) -> *const Node;
}

struct Motion {
    from: Style,
    target: Style,
    started: u32,
    seen: u32,
}

impl Motion {
    fn sample(&self, frame: u32) -> Style {
        let age = frame - self.started;
        let to = self.target;
        if age >= 9 {
            return to;
        }

        let left = 1. - age as f32 / 9.;
        let factor = 1. - left * left * left;
        let mix = |a: f32, b: f32| a + (b - a) * factor;
        let blend = |a: u32, b: u32| {
            (0..32).step_by(8).fold(0, |color, shift| {
                let channel = |v: u32| ((v >> shift) & 255u32) as f32;
                color | ((mix(channel(a), channel(b)).round() as u32) << shift)
            })
        };
        let a = self.from;
        Style {
            color: blend(a.color, to.color),
            text_color: blend(a.text_color, to.text_color),
            width: mix(a.width, to.width),
            height: mix(a.height, to.height),
            radius: mix(a.radius, to.radius),
            ml: mix(a.ml, to.ml),
            mr: mix(a.mr, to.mr),
            mt: mix(a.mt, to.mt),
            mb: mix(a.mb, to.mb),
            pl: mix(a.pl, to.pl),
            pr: mix(a.pr, to.pr),
            pt: mix(a.pt, to.pt),
            pb: mix(a.pb, to.pb),
        }
    }
}

#[derive(Default)]
pub struct Scene {
    kind: u32,
    pub aligned: bool,
    pub scrolling: bool,
    motions: Vec<Option<Motion>>,
}

impl Scene {
    pub fn new(name: &str) -> Self {
        let key = std::ffi::CString::new(name).unwrap();
        let kind = unsafe { scene_index(key.as_ptr()) };
        assert!(kind >= 0, "unknown scene {name}");
        Self {
            kind: kind as u32,
            aligned: name == "aligned",
            scrolling: name == "scrolling",
            motions: Vec::new(),
        }
    }

    fn animate(&mut self, id: usize, target: Style, frame: u32) -> Style {
        if self.motions.len() <= id {
            self.motions.resize_with(id + 1, || None);
        }

        let slot = &mut self.motions[id];
        if let Some(motion) = slot
            && motion.seen + 1 == frame
        {
            motion.seen = frame;
            let current = motion.sample(frame);
            if motion.target != target {
                motion.from = current;
                motion.target = target;
                motion.started = frame;
            }

            return current;
        }

        *slot = Some(Motion {
            from: target,
            target,
            started: frame,
            seen: frame,
        });
        target
    }

    fn node(&mut self, nodes: &[Node], index: usize, frame: u32) -> AnyElement {
        let n = &nodes[index];
        let s = if n.animation_id == 0 {
            n.style
        } else {
            self.animate(n.animation_id as usize, n.style, frame)
        };
        let mut item = div()
            .flex()
            .flex_none()
            .ml(px(s.ml))
            .mr(px(s.mr))
            .mt(px(s.mt))
            .mb(px(s.mb))
            .pl(px(s.pl))
            .pr(px(s.pr))
            .pt(px(s.pt))
            .pb(px(s.pb));
        if index == 0 {
            item = item.size_full();
        }

        if s.width > 0. {
            item = item.w(px(s.width));
        }

        if s.height > 0. {
            item = item.h(px(s.height));
        }

        if s.color != 0 {
            item = item.bg(rgba(s.color)).rounded(px(s.radius));
        }

        if n.column != 0 {
            item = item.flex_col();
        }

        if n.clip != 0 {
            item = item.overflow_hidden();
        }

        item = if n.center != 0 {
            item.items_center().justify_center()
        } else {
            item.items_start()
        };

        if !n.label.is_null() {
            let label = unsafe { CStr::from_ptr(n.label) }.to_str().unwrap();
            item = item.text_color(rgba(s.text_color));
            if n.font_size != 0 {
                let size = n.font_size as f32;
                item = item.text_size(px(size)).line_height(px(size * 1.35));
            }

            if n.wrap != 0 {
                item = item.whitespace_normal().child(div().w_full().child(label));
            } else {
                item = item.child(label);
            }

            if n.button_id != 0 {
                let button = item.id(n.button_id as usize).on_click(|_, _, _| {});
                return button
                    .when(self.aligned, |button| {
                        button.hover(|style| style.bg(rgba(0x313d50ff)))
                    })
                    .into_any_element();
            }
        } else {
            let mut child = index + 1;
            while child < n.end as usize {
                item = item.child(self.node(nodes, child, frame));
                child = nodes[child].end as usize;
            }
        }

        item.into_any_element()
    }

    pub fn render(&mut self, frame: u32) -> AnyElement {
        let nodes = unsafe {
            let ptr = scene_layout(self.kind, frame);
            std::slice::from_raw_parts(ptr, (*ptr).end as usize)
        };
        self.node(nodes, 0, frame)
    }
}
