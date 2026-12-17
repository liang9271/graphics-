## Silver Level: Real-time OpenGL Rasterizer

cmake --build buildVCPkg --target glfwExample mainCode`, then run
`./buildVCPkg/OpenGL/glfwExample

These are the same two-sphere scene. The ray tracer intersects smooth spheres
and supports shadow rays; the rasterizer uses tessellated triangles and depth
testing, so silhouettes and highlights differ.

Render/capture the comparison from the repository root:

cmake --build buildVCPkg --target mainCode glfwExample

./buildVCPkg/src/mainCode --inputfile src/scenes/final_project.json --outputfile renders/side_by_side_raytracer.png --width 1032 --height 1000 --no-preview
./buildVCPkg/OpenGL/glfwExample --capture renders/side_by_side_rasterizer.png

open renders/side_by_side_raytracer.png renders/side_by_side_rasterizer.png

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