## Silver Level: Real-time OpenGL Rasterizer

Repository: [liang9271/graphics-](https://github.com/liang9271/graphics-)

The OpenGL application renders an animated solar system with tessellated
spheres, orbit rings, a procedural star background, Lambertian and Blinn-Phong
GLSL shaders, and a mouse-look camera. It can also load a Wavefront OBJ mesh.

### Build and run

Install CMake, vcpkg, and the required graphics dependencies. Set `VCPKG_ROOT`
to your vcpkg directory, then from the repository root run:

```sh
cmake --preset=default
cmake --build buildVCPkg --target glfwExample mainCode
./buildVCPkg/OpenGL/glfwExample
```

Load an OBJ triangle mesh by passing its path:

```sh
./buildVCPkg/OpenGL/glfwExample path/to/model.obj
```

The loader triangulates polygon faces and rebuilds missing normals. The default
creative scene is the animated solar system. Use `1` or `2` to switch shading
for an optional loaded mesh.

### Interactive camera controls

| Input | Action |
| --- | --- |
| Mouse movement | Look left/right and up/down (mouse-look) |
| `W` / `S` | Move up / down in world space |
| `A` / `D` | Move left / right relative to the camera |
| `Q` / `E` | Move forward / backward in the view direction |
| Left Shift | Move faster |
| `1` / `2` | Lambertian / Blinn-Phong shading for the loaded mesh |
| `T` | Print current FPS |
| Escape | Close the application |

### Ray tracer vs. rasterizer

The two images below show the same scene from
[`src/scenes/final_project.json`](src/scenes/final_project.json): two spheres
(red Lambertian and blue Blinn-Phong), the same point light, camera, and
background. The rasterizer comparison capture uses tessellated triangle
spheres with the matching transforms and material parameters.

| Ray tracer | OpenGL rasterizer |
| --- | --- |
| ![Ray-traced two-sphere scene](renders/side_by_side_raytracer.png) | ![Rasterized two-sphere scene](renders/side_by_side_rasterizer.png) |

The ray tracer intersects mathematically smooth spheres and evaluates lighting
per ray; the rasterizer draws finite triangle meshes and interpolates vertex
normals across their faces. This can produce slight differences in silhouettes
and specular highlights. The ray tracer supports shadow/reflection rays, while
this rasterizer currently uses depth testing but does not implement shadow
mapping or reflections; this comparison scene has no ground plane, so cast
shadows are not prominent in either image. Both images are saved as PNG files
in `renders/`.

Regenerate the comparison images from the repository root:

```sh
./buildVCPkg/src/mainCode --inputfile src/scenes/final_project.json \
  --outputfile renders/side_by_side_raytracer.png --width 1032 --height 1000 \
  --no-preview
./buildVCPkg/OpenGL/glfwExample --capture renders/side_by_side_rasterizer.png
```

### Creative real-time scene

The default animated solar-system scene features eight colored orbiting planets,
a lit Sun, orbit rings, and animated stars; the camera controls above let you
fly around it in real time. A sample frame is included here:

![Creative OpenGL solar-system scene](renders/creative_solar_system.png)

To reproduce the sample capture, run:

```sh
./buildVCPkg/OpenGL/glfwExample --capture-scene \
  renders/creative_solar_system.png
```.



## Bronze Extension: Bounding Volume Hierarchy

A Bounding Volume Hierarchy (BVH) speeds up ray tracing by organizing shapes
into a tree of bounding boxes. Instead of testing every ray against every
shape, the renderer first checks the boxes and skips shapes inside boxes the
ray misses.

### How the BVH works in this renderer

1. Each sphere and triangle calculates an axis-aligned bounding box around
   itself.
2. When the scene is first queried, its shapes are sorted into a binary tree.
   The tree splits shapes around the middle of their box centers along the
   widest axis. Each leaf holds at most four shapes.
3. For each ray, the renderer checks the tree boxes. If a box is missed, all
   shapes inside it are skipped. In a leaf, it tests the ray against its
   shapes and keeps the nearest hit.
4. If a shape is added, the tree is marked out of date and rebuilt at the next
   intersection query. Primary, shadow, and reflection rays all use the same
   scene intersection method.

The original brute-force intersection method is retained so the benchmark can
compare both approaches and verify that they produce the same image.

### Build, test, and render
cmake --preset=default -DCMAKE_BUILD_TYPE=Release
cmake --build buildVCPkg --target mainCode bvhBenchmark utest_bvh
ctest --test-dir buildVCPkg --output-on-failure


The configure step requires the project dependencies described in the
vcpkg setup section below. The test command runs the unit tests, including
checks that BVH and brute-force intersections return the same nearest shape.

Render the built-in scene as a 1000x1000 PNG without opening the preview:

./buildVCPkg/src/mainCode --no-preview --width 1000 --height 1000 \
  --outputfile render.png

Run the benchmark:
./buildVCPkg/src/bvhBenchmark


# vcpkg - Generalized Build Instructions for Windows, macos and Linux

Once you have some of the items above, it's time to make sure you've got vcpkg ready on your development machine.

We support a more generalized build system using vcpkg [https://learn.microsoft.com/en-us/vcpkg/get_started/overview](https://learn.microsoft.com/en-us/vcpkg/get_started/overview) and CMake build presets. Vcpkg is a C++ package manager used to pull the dependencies needed to build this code. When used in this way, the cmake build system will pull the needed requirements and not rely on installed system dependencies (meaning you shouldn't have to install all sorts of things, ideally). This can result in the initial build being a little slower as the required dependencies are pulled and compiled, but it does mean that you do not have to manually install our dependencies.

## Setting up vcpkg

setup vcpkg, you will need to clone the vcpkg repository and setup environment variables that CMake can use to locate your vcpkg install.  More information on vcpkg and specific details for setting it up on different systems (Windows vs. Linux-based systems) can be found here: [https://learn.microsoft.com/en-us/vcpkg/get_started/overview](https://learn.microsoft.com/en-us/vcpkg/get_started/overview). 

Determine a location where you want vcpkg installed. It can be in system location for all users or cloned into your own user account. After cloning, be sure to run the bootstrap batch file in the vcpkg folder.

### TLDR; On Windows

Using git-bash, change directories to where you store your development files. Then, clone vcpkg, as shown below:

```
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
bootstrap-vcpkg.bat
```

Next, you will need to create the VCPKG_ROOT environment variable to point to the location of the vcpkg local repository on your system. You should also add the vcpkg root to your PATH variable. The following focuses on Windows, but the same ideas are needed on Unix systems and your shell's environment variables. On Windows, the ideal way to do this so that it is permanent is to set the variables using the Windows System Environment Variables panel from Settings. You can get to this by searching for Environment in the Windows menu. You will need something like the following:

```
VCPKG_ROOT = "C:\path\to\vcpkg"
```
Then, make sure the VCPKG_ROOT is also in your user Path variable.  You should be able to just add another folder path to the VCPKG_ROOT location.

You will need to quit your Powershell (or git-bash) after this and bring up a new window so the PATH variable information gets propoated.


### TLDR; On Linux and macOS

Using a terminal, change directories to where you store your development files. Then, clone vcpkg, as shown below:

```
git clone https://github.com/microsoft/vcpkg.git
cd vcpkg
./bootstrap-vcpkg.sh
```

Next, you will need to create the VCPKG_ROOT environment variable to point to the location of the vcpkg local repository on your system. You should also add the vcpkg root to your PATH variable. On Linux, you will need to determine which shell environment you use.  For bash, you would edit the ~/.bashrc file, and modify the PATH variable a bit, as shown below:

```
export VCPKG_ROOT=/home/willemsn/dev/vcpkg
export PATH="$PATH":"$VCPKG_ROOT"
```

The instructions are similar for macOS. Determine which shell you use (typically zsh), and then add similar lines to the ~/.zprofile file.

Then, when you restart your terminals, you should be able to run the vcpkg program:
```
vcpkg
```

...........................................................................................................
LAB1

setting up the vcpkg and configuring with CMake
cd buildVCPkg
cmake --build

created a new folder: renderlib
using vec3 given code 
run
./renderlib/mainCode under buildVCPkg
run 
./renderlib/mainCode > image.ppm
to save the result

run
./OpenGL/glfwExample
to show the image and get screenshot

create a new file name:utest_vec3.cpp under /starterCode/buildVCPkg/utest
wirte the unitest

go to /starterCode/Utest/CMakeLists
and remove the failure and add the new file name without the .cpp

go to /starterCode/buildVCPkg, and cmake --build, also run make and getting the result back.

LAB 2

creating Framebuffer.h and framebuffer.cpp

change mainCode.cpp 

add libraries to CMakeList.txt, run ./src/mainCode to open a live preview window.
The render is also saved as test_lerp.png; press Escape to close the preview.
Rebuild and run mainCode again after changing the source.

cmake project

create a unitest for the ray, for store and when t =0 and 1, negative t and positive t, and no change at all.  

create a camera.h file for camera


LAB 3
set up the camera position and sphere, use x and y as coordinate to get pixels,
ray direction is from the pxiel - camera position
and givethe sphere color if the ray has intersection with it otherwise use differnt color for the background
 
LAB 4
updated hitsturcture structure in Shape class, contains p, normal, t, r. point where the ray hits the sphere and surface normal, 
distance of the ray and where it hits intersection, and when the ray hits the sphere. 

updated shader infrasturcture, virtual rayColor() function, it allows different type of shaders to calculate the colors of surfaces. 

lambertian shader: with point light at 0, 10, 5

blinnphong shader: calculates specular highlight

i also impletmented two sphere in one scene for a easy comparasion and fliiped the scene for png image.


Programming Skill Development - Bronze Level

I implemented the option to be able to put in the width and length when open the png file, so i can change the size of the window by typing "./buildVCPkg/src/mainCode --outputfile test_lerp.png"

i adjusted the camera positiona and triangle distance from the camera, implemented spheres and shader of it, point lights for the highlight and mirrored sphere for all the lights that it reflected of.

i also implemented two mirrored spheres just to fill up the scnece a bit more, and they are currently in differnt posion on the triangle as the ground, changed blackground like space just for a good looking.

shadows are appearing for the detail of the sphere.

implemented anti-aliasing in the render, and it prevents jagging.

Json 
I integrated the provided JSON scene parser with my renderer. The parser reads a scene sceneloader uses those values to create the camera, shaders, point lights, and supported shapes, then adds them to the scene. Features that are not supported yet, such as area lights and environment maps, report an error.

To render a scene, run:
cmake --build . --target mainCode
./src/mainCode --inputfile ../sceneData/scenes_A/oneSphere.json --outputfile oneSphere.png --width 512 --height 512

tianyiliang@Tianyis-MacBook-Pro starterCode % cmake --build . --target mainCode
[ 27%] Built target cs4212-util
[100%] Built target mainCode




Extension BVH 
It renders 108 diffuse spheres and a ground triangle at 1000x1000 with four rays per pixel. 
using Apple M2 Pro to render.
each shape has a bounding box around it, the scene make thpse boxes into a tree, then splitting them to small groups.

Scene: 108 Lambertian spheres and 1 triangle
Image: 1000x1000, 4 rays per pixel
BVH build: 0.03 ms
Median BVH render (3 runs): 495.31 ms
Median brute-force render (3 runs): 1238.72 ms
Speedup: 2.50x
Image comparison: identical