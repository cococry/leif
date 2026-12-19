<img align="left" style="width:100px" src="https://github.com/cococry/leif/blob/leif-2.0/branding/logo.png" width="100px">

**leif.h is a single-header, high-performance immediate-mode UI framework**

***TL;DR:*** leif is a single-header library that accumulates UI elements along with input events and produces **packed draw commands** alongside **damaged regions**, [reducing frame-times by up to 50% and GPU times by up to 80%](https://github.com) compared with full composition.      

The library is designed to give embedding applications full control over their event loop, explicitly supporting **both blocking and polling loops**. Write intimidate-mode UI even in a blocking application just as you would in a polling one, and have fun with all that extra battery life. 

**Layout, animations, and a comprehensive styling system** all fit naturally together out of the box. All you need to bring is a renderer and, if your application is interactive, an input backend.

leif also comes with batteries included, if you like. [runara](https://github.com/cococry/runara), a high-performance Vulkan and OpenGL renderer, is fully integrated and enabled by default.    

---
