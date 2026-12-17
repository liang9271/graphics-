// Standard C++ tools for exiting, math, printing, text, and lists.
#include <cstdlib>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
// GLEW exposes modern OpenGL commands; GLFW creates the window and reads input.
#include <GL/glew.h>
#include <GLFW/glfw3.h>
// Tell GLM to use radians in functions such as glm::rotate.
#define GLM_FORCE_RADIANS
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "GLSL.h"
#include "png++/png.hpp"
#include "model_obj.h"

int CheckGLErrors(const char *s)
{
    int errCount = 0;
    return errCount;
}

GLuint loadTexture(const std::string& filename)
{
    // A texture is an image stored on the GPU. It is sampled by a fragment shader.
    std::cout << "Reading texture map data from file: " << filename << std::endl;
    png::image<png::rgb_pixel> image(filename);
    // PNG++ loads the image on the CPU; these values describe its size.
    const size_t width = image.get_width();
    const size_t height = image.get_height();
    // RGB means one red, green, and blue value for every pixel.
    std::vector<png::byte> pixels(width * height * 3);

    size_t index = 0;
    for (size_t row = 0; row < height; ++row) {
        for (size_t col = 0; col < width; ++col) {
            // This read is flipped vertically because PNG and OpenGL use
            // opposite vertical directions.
            const png::rgb_pixel pixel = image[height - row - 1][col];
            // Copy the pixel's three color values into a simple byte array.
            pixels[index++] = pixel.red;
            pixels[index++] = pixel.green;
            pixels[index++] = pixel.blue;
        }
    }

    // Create one texture object and save its GPU identifier.
    GLuint textureID = 0;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    // REPEAT allows texture coordinates to wrap horizontally.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    // CLAMP prevents the bottom/top texture edge from repeating.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    // LINEAR smoothly blends nearby texture pixels when the image is enlarged
    // or viewed from a different distance.
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    // There are no extra bytes between RGB pixel rows.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    // Copy the CPU pixel array into GPU texture memory.
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8,
                 static_cast<GLsizei>(width), static_cast<GLsizei>(height), 0,
                 GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    // Restore the normal row alignment for later OpenGL operations.
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    // Finish configuring this texture; 0 means "no texture is bound".
    glBindTexture(GL_TEXTURE_2D, 0);
    return textureID;
}

GLuint createSolidTexture(unsigned char red, unsigned char green,
                          unsigned char blue)
{
    // A one-pixel texture gives planets a uniform color.
    const unsigned char pixel[] = {red, green, blue};
    GLuint textureID = 0;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, 1, 1, 0, GL_RGB,
                 GL_UNSIGNED_BYTE, pixel);
    glBindTexture(GL_TEXTURE_2D, 0);
    return textureID;
}

struct MouseLookState {
    // firstMouse prevents the first mouse event from creating a large jump.
    bool firstMouse = true;
    double lastX = 0.0;
    double lastY = 0.0;
    // Negative yaw initially looks toward the negative Z direction.
    float yaw = -90.0f;
    float pitch = 0.0f;
};

void handleMouseMovement(GLFWwindow* window, double xPosition,
                         double yPosition)
{
    // Window user data lets the GLFW callback find this custom mouse state.
    auto* mouseLook =
        static_cast<MouseLookState*>(glfwGetWindowUserPointer(window));
    if (mouseLook == nullptr) {
        return;
    }

    // Ignore the first mouse position because no earlier position exists.
    if (mouseLook->firstMouse) {
        mouseLook->lastX = xPosition;
        mouseLook->lastY = yPosition;
        mouseLook->firstMouse = false;
        return;
    }

    // 0.1 degree is added for each pixel moved on the mouse.
    constexpr float sensitivity = 0.1f;
    // Moving the mouse left/right changes yaw.
    mouseLook->yaw +=
        static_cast<float>(xPosition - mouseLook->lastX) * sensitivity;
    // Moving the mouse up/down changes pitch. This sign also feels natural.
    mouseLook->pitch +=
        static_cast<float>(mouseLook->lastY - yPosition) * sensitivity;
    // Remember this position for the next mouse movement callback.
    mouseLook->lastX = xPosition;
    mouseLook->lastY = yPosition;

    // Clamp pitch so the camera cannot rotate completely upside down.
    if (mouseLook->pitch > 89.0f) {
        mouseLook->pitch = 89.0f;
    } else if (mouseLook->pitch < -89.0f) {
        mouseLook->pitch = -89.0f;
    }
}

int main(int argc, char** argv)
{
    bool comparisonMode = false;
    std::string capturePath;
    std::string meshPath;
    for (int i = 1; i < argc; ++i) {
        const std::string argument(argv[i]);
        if (argument == "--comparison") {
            comparisonMode = true;
        } else if (argument == "--capture" && i + 1 < argc) {
            comparisonMode = true;
            capturePath = argv[++i];
        } else if (argument == "--capture-scene" && i + 1 < argc) {
            capturePath = argv[++i];
        } else if (meshPath.empty()) {
            meshPath = argument;
        } else {
            std::cerr << "Unexpected argument: " << argument << std::endl;
            return EXIT_FAILURE;
        }
    }

    // VBO = vertex buffer object: data stored in GPU memory.
    // VAO = vertex array object: explains how GPU vertex data is organized.
    GLuint sphereVBO;
    GLuint sphereVAO;
    GLuint backgroundVBO;
    GLuint backgroundVAO;
    GLuint orbitVBO;
    GLuint orbitVAO;
    // Initialize GLFW before creating a window or asking about input.
    if (!glfwInit()) {
        exit (-1);
    }

    // Request a modern core OpenGL context that supports 4.1 features.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    // Create a square 1000 by 1000 window.
    int winWidth = 1000;
    // Aspect ratio compares width to height and is used by perspective projection.
    float aspectRatio = 1.0;
    int winHeight = winWidth / aspectRatio;
    
    GLFWwindow* window = glfwCreateWindow(winWidth, winHeight, "GLFW Example", NULL, NULL);
    if (!window) {
        std::cerr << "GLFW did not create a window!" << std::endl;
        
        glfwTerminate();
        return -1;
    }
    // The context contains all OpenGL state for this window.
    glfwMakeContextCurrent(window);
    // Store camera direction state with the window.
    MouseLookState mouseLook;
    if (comparisonMode) {
        mouseLook.pitch = -14.0f;
    }
    glfwSetWindowUserPointer(window, &mouseLook);
    // Hide the cursor so mouse movement acts like a camera look control.
    if (!comparisonMode) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    }
    // Call handleMouseMovement whenever the mouse position changes.
    glfwSetCursorPosCallback(window, handleMouseMovement);

    // GLEW loads the addresses of modern OpenGL commands.
    glewExperimental = GL_TRUE;
    GLenum err=glewInit();
    if(err != GLEW_OK) {
        std::cerr <<"GLEW Error! glewInit failed, exiting."<< std::endl;
        exit(EXIT_FAILURE);
    }

    const GLubyte* renderer = glGetString (GL_RENDERER);
    const GLubyte* version = glGetString (GL_VERSION);
    std::cout << "Renderer: " << renderer << std::endl;
    std::cout << "OpenGL version supported: " << version << std::endl;

    // Depth testing prevents surfaces behind other surfaces from being visible.
    glEnable(GL_DEPTH_TEST);
    // A smaller depth value is considered closer to the camera.
    glDepthFunc(GL_LESS);
    // Use this dark blue-purple color when no other pixel is drawn.
    if (comparisonMode) {
        glClearColor(0.60f, 0.80f, 1.0f, 1.0f);
    } else {
        glClearColor(0.015f, 0.012f, 0.055f, 1.0f);
    }

    int fb_width, fb_height;
    glfwGetFramebufferSize(window, &fb_width, &fb_height);
    aspectRatio = static_cast<float>(fb_width) /
                  static_cast<float>(fb_height);
    // The viewport maps GPU normalized coordinates to window pixels.
    glViewport(0, 0, fb_width, fb_height);

    // A 45-degree perspective projection makes distant objects appear smaller.
    glm::mat4 projectionMatrix = glm::perspective(
        glm::radians(comparisonMode ? 64.0f : 45.0f),
        aspectRatio, 0.1f, 100.0f);

    GLint major_version;
    glGetIntegerv(GL_MAJOR_VERSION, &major_version);
    std::cout << "GL_MAJOR_VERSION: " << major_version << std::endl;

    // Latitude is the number of rows from the sphere's top to bottom.
    constexpr unsigned int latitudeSegments = 32;
    // Longitude is the number of columns around the sphere.
    constexpr unsigned int longitudeSegments = 64;
    // The base sphere has a radius of 1.5 units.
    constexpr float sphereRadius = 1.5f;
    // pi is used to convert sphere angles into radians.
    constexpr float pi = 3.14159265358979323846f;
    // Store all sphere vertices on the CPU until they are copied to the GPU.
    std::vector<float> sphereVertices;
    sphereVertices.reserve(latitudeSegments * longitudeSegments * 6 * 8);

    // This lambda creates one sphere vertex from latitude and longitude numbers.
    const auto appendSphereVertex = [&](unsigned int latitude,
                                        unsigned int longitude) {
        // u and v are 2D texture coordinates in the range 0 to 1.
        const float u = static_cast<float>(longitude) / longitudeSegments;
        const float v = 1.0f -
                        static_cast<float>(latitude) / latitudeSegments;
        // theta moves vertically from the north pole to the south pole.
        const float theta = pi * static_cast<float>(latitude) /
                            latitudeSegments;
        // phi moves horizontally around the sphere.
        const float phi = 2.0f * pi * u;
        // For a unit sphere, the normal vector also points from the center
        // toward the vertex position.
        const glm::vec3 normal(std::sin(theta) * std::cos(phi),
                               std::cos(theta),
                               std::sin(theta) * std::sin(phi));
        // Multiply the normal by the radius to get the vertex position.
        const glm::vec3 position = sphereRadius * normal;

        // Eight floats belong to each vertex: 3 position, 3 normal, 2 texture.
        sphereVertices.insert(sphereVertices.end(), {
            position.x, position.y, position.z,
            normal.x, normal.y, normal.z,
            u, v
        });
    };

    // Walk through every latitude and longitude grid cell.
    for (unsigned int latitude = 0; latitude < latitudeSegments; ++latitude) {
        for (unsigned int longitude = 0; longitude < longitudeSegments;
             ++longitude) {
            // One grid cell becomes two triangles. All six vertices make
            // each pair of triangles.
            appendSphereVertex(latitude, longitude);
            appendSphereVertex(latitude + 1, longitude + 1);
            appendSphereVertex(latitude + 1, longitude);
            appendSphereVertex(latitude, longitude);
            appendSphereVertex(latitude, longitude + 1);
            appendSphereVertex(latitude + 1, longitude + 1);
        }
    }

    // Divide the float count by 8 because each vertex has eight floats.
    const GLsizei sphereVertexCount =
        static_cast<GLsizei>(sphereVertices.size() / 8);
    // OpenGL needs the buffer size in bytes.
    const GLsizeiptr vertexBufferSize =
        static_cast<GLsizeiptr>(sphereVertices.size() * sizeof(float));

    // Generate and fill the GPU buffer that holds sphere vertex data.
    glGenBuffers(1, &sphereVBO);
    glBindBuffer(GL_ARRAY_BUFFER, sphereVBO);
    glBufferData(GL_ARRAY_BUFFER, vertexBufferSize, sphereVertices.data(),
                 GL_STATIC_DRAW);

    // The VAO records how this vertex data is divided into attributes.
    glGenVertexArrays(1, &sphereVAO);
    glBindVertexArray(sphereVAO);

    // Attribute 0 is position: three floats at the start of each vertex.
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          8 * sizeof(GLfloat), (void*)0);

    // Attribute 1 is normal: three floats beginning after position.
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                          8 * sizeof(GLfloat),
                          (void*)(3 * sizeof(GLfloat)));

    // Attribute 2 is texture coordinate: two floats after position and normal.
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE,
                          8 * sizeof(GLfloat),
                          (void*)(6 * sizeof(GLfloat)));

glBindVertexArray(0);

glBindBuffer(GL_ARRAY_BUFFER, 0);

        // The background is two triangles that cover the entire screen.
        std::vector<float> backgroundVertices{
            -1.0f, -1.0f,
             1.0f, -1.0f,
             1.0f,  1.0f,
            -1.0f, -1.0f,
             1.0f,  1.0f,
            -1.0f,  1.0f
        };
        // Upload the six corner positions and explain attribute layout.
        glGenBuffers(1, &backgroundVBO);
        glBindBuffer(GL_ARRAY_BUFFER, backgroundVBO);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(backgroundVertices.size() * sizeof(float)),
                     backgroundVertices.data(), GL_STATIC_DRAW);
        glGenVertexArrays(1, &backgroundVAO);
        glBindVertexArray(backgroundVAO);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
                              2 * sizeof(GLfloat), (void*)0);
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

    // 128 points make an orbit line appear smooth.
    constexpr GLsizei orbitSegments = 128;
    std::vector<float> orbitVertices;
    orbitVertices.reserve(orbitSegments * 3);
    // Convert each segment number into an angle around a circle.
    for (GLsizei i = 0; i < orbitSegments; ++i) {
        const float angle = 2.0f * pi * static_cast<float>(i) /
                            static_cast<float>(orbitSegments);
        orbitVertices.push_back(std::cos(angle));
        orbitVertices.push_back(std::sin(angle));
        orbitVertices.push_back(0.0f);
    }
    // Upload the orbit points to a GPU buffer.
    glGenBuffers(1, &orbitVBO);
    glBindBuffer(GL_ARRAY_BUFFER, orbitVBO);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(orbitVertices.size() * sizeof(float)),
                 orbitVertices.data(), GL_STATIC_DRAW);
    glGenVertexArrays(1, &orbitVAO);
    glBindVertexArray(orbitVAO);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          3 * sizeof(GLfloat), (void*)0);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

sphereVertices.clear();

// Optional OBJ loading gives the application support for general triangle
// meshes in addition to the procedurally generated sphere meshes.
GLuint meshVBO = 0;
GLuint meshVAO = 0;
GLsizei meshVertexCount = 0;
if (!meshPath.empty()) {
    ModelOBJ mesh;
    if (mesh.import(meshPath.c_str(), true)) {
        mesh.normalize(3.0f, true);
        std::vector<float> meshVertices;
        meshVertices.reserve(mesh.getNumberOfIndices() * 8);

        const int* indices = mesh.getIndexBuffer();
        for (int i = 0; i < mesh.getNumberOfIndices(); ++i) {
            const ModelOBJ::Vertex& vertex = mesh.getVertex(indices[i]);
            float u = mesh.hasTextureCoords() ? vertex.texCoord[0] : 0.0f;
            float v = mesh.hasTextureCoords() ? vertex.texCoord[1] : 0.0f;
            meshVertices.insert(meshVertices.end(), {
                vertex.position[0], vertex.position[1], vertex.position[2],
                vertex.normal[0], vertex.normal[1], vertex.normal[2],
                u, v
            });
        }

        meshVertexCount =
            static_cast<GLsizei>(meshVertices.size() / 8);
        glGenBuffers(1, &meshVBO);
        glBindBuffer(GL_ARRAY_BUFFER, meshVBO);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(
                         meshVertices.size() * sizeof(float)),
                     meshVertices.data(), GL_STATIC_DRAW);
        glGenVertexArrays(1, &meshVAO);
        glBindVertexArray(meshVAO);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                              8 * sizeof(GLfloat), (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                              8 * sizeof(GLfloat),
                              (void*)(3 * sizeof(GLfloat)));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE,
                              8 * sizeof(GLfloat),
                              (void*)(6 * sizeof(GLfloat)));
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        std::cout << "Loaded OBJ mesh: " << meshPath << " ("
                  << mesh.getNumberOfTriangles() << " triangles)"
                  << std::endl;
    } else {
        std::cerr << "Could not load OBJ mesh: " << meshPath << std::endl;
    }
}

// Planet shader: transform sphere vertices and calculate texture-based lighting.
sivelab::GLSLObject shader;
shader.addShader("vertexShader_withMatrixTransformation.glsl",
                 sivelab::GLSLObject::VERTEX_SHADER);
shader.addShader("fragmentShader_blinnPhongTexture.glsl",
                 sivelab::GLSLObject::FRAGMENT_SHADER);
shader.createProgram();

 // Holds the two shaders that together draw the galaxy background.
 sivelab::GLSLObject backgroundShader;
 // Read and compile the vertex shader from the project's working directory.
 backgroundShader.addShader("backgroundVertex.glsl",
                            sivelab::GLSLObject::VERTEX_SHADER);
 // Read and compile the fragment shader from the project's working directory.
 backgroundShader.addShader("backgroundFragment.glsl",
                            sivelab::GLSLObject::FRAGMENT_SHADER);
 // Attach both compiled shaders and link them into one GPU program.
 backgroundShader.createProgram();
 // Find the fragment shader's resolution input so C++ can send the window size.
 GLuint backgroundResolutionID =
     backgroundShader.createUniform("resolution");
 // Find the fragment shader's time input so C++ can animate star twinkle.
 GLuint backgroundTimeID = backgroundShader.createUniform("time");

// Orbit shader: transform the 128 circle vertices and draw them as lines.
sivelab::GLSLObject orbitShader;
orbitShader.addShader("orbitVertex.glsl",
                      sivelab::GLSLObject::VERTEX_SHADER);
orbitShader.addShader("orbitFragment.glsl",
                      sivelab::GLSLObject::FRAGMENT_SHADER);
orbitShader.createProgram();
GLuint orbitProjMatrixID = orbitShader.createUniform("projMatrix");
GLuint orbitViewMatrixID = orbitShader.createUniform("viewMatrix");
GLuint orbitModelMatrixID = orbitShader.createUniform("modelMatrix");
GLuint orbitColorID = orbitShader.createUniform("orbitColor");

// Sun shader: reuse the sphere and model/view/projection setup, but use an
// emissive-style fragment shader instead of texture-and-light shading.
sivelab::GLSLObject sunShader;
sunShader.addShader("vertexShader_withMatrixTransformation.glsl",
                    sivelab::GLSLObject::VERTEX_SHADER);
sunShader.addShader("fragmentShader_emissive.glsl",
                    sivelab::GLSLObject::FRAGMENT_SHADER);
sunShader.createProgram();
GLuint sunProjMatrixID = sunShader.createUniform("projMatrix");
GLuint sunViewMatrixID = sunShader.createUniform("viewMatrix");
GLuint sunModelMatrixID = sunShader.createUniform("modelMatrix");
GLuint sunNormalMatrixID = sunShader.createUniform("normalMatrix");
GLuint sunColorID = sunShader.createUniform("sunColor");

// Separate mesh shaders make the two core shading models available in GLSL.
sivelab::GLSLObject lambertianMeshShader;
lambertianMeshShader.addShader(
    "vertexShader_withMatrixTransformation.glsl",
    sivelab::GLSLObject::VERTEX_SHADER);
lambertianMeshShader.addShader(
    "fragmentShader_lambertian.glsl",
    sivelab::GLSLObject::FRAGMENT_SHADER);
lambertianMeshShader.createProgram();
GLuint lambertianProjID =
    lambertianMeshShader.createUniform("projMatrix");
GLuint lambertianViewID =
    lambertianMeshShader.createUniform("viewMatrix");
GLuint lambertianModelID =
    lambertianMeshShader.createUniform("modelMatrix");
GLuint lambertianNormalMatrixID =
    lambertianMeshShader.createUniform("normalMatrix");
GLuint lambertianLightPosID =
    lambertianMeshShader.createUniform("lightPosWorld");
GLuint lambertianDiffuseID =
    lambertianMeshShader.createUniform("diffuseColor");
GLuint lambertianIntensityID =
    lambertianMeshShader.createUniform("lightIntensity");

sivelab::GLSLObject blinnPhongMeshShader;
blinnPhongMeshShader.addShader(
    "vertexShader_withMatrixTransformation.glsl",
    sivelab::GLSLObject::VERTEX_SHADER);
blinnPhongMeshShader.addShader(
    "fragmentShader_blinnPhong.glsl",
    sivelab::GLSLObject::FRAGMENT_SHADER);
blinnPhongMeshShader.createProgram();
GLuint blinnProjID =
    blinnPhongMeshShader.createUniform("projMatrix");
GLuint blinnViewID =
    blinnPhongMeshShader.createUniform("viewMatrix");
GLuint blinnModelID =
    blinnPhongMeshShader.createUniform("modelMatrix");
GLuint blinnNormalMatrixID =
    blinnPhongMeshShader.createUniform("normalMatrix");
GLuint blinnLightPosID =
    blinnPhongMeshShader.createUniform("lightPosWorld");
GLuint blinnEyePosID =
    blinnPhongMeshShader.createUniform("eyePosWorld");
GLuint blinnDiffuseID =
    blinnPhongMeshShader.createUniform("diffuseColor");
GLuint blinnSpecularID =
    blinnPhongMeshShader.createUniform("specularColor");
GLuint blinnShininessID =
    blinnPhongMeshShader.createUniform("shininess");
GLuint blinnIntensityID =
    blinnPhongMeshShader.createUniform("lightIntensity");

// Uniform IDs let C++ send texture, matrix, light, and material values to GLSL.
GLuint diffuseSamplerID = shader.createUniform("diffuseTexture");
GLuint specularSamplerID = shader.createUniform("specularTexture");
GLuint projMatrixID = shader.createUniform("projMatrix");
GLuint viewMatrixID = shader.createUniform("viewMatrix");
GLuint modelMatrixID = shader.createUniform("modelMatrix");
GLuint normalMatrixID = shader.createUniform("normalMatrix");
GLuint lightPosWorldID = shader.createUniform("lightPosWorld");
GLuint eyePosWorldID = shader.createUniform("eyePosWorld");
GLuint specularComponentID = shader.createUniform("specularComponent");
GLuint shininessID = shader.createUniform("shininess");
GLuint lightIntensityID = shader.createUniform("lightIntensity");


// Camera position: 17 units toward the positive Z side, looking toward the scene.
glm::vec3 m_pos = comparisonMode
    ? glm::vec3(0.0f, 3.0f, 8.0f)
    : (capturePath.empty() ? glm::vec3(0.0f, 0.0f, 17.0f)
                           : glm::vec3(0.0f, 0.0f, 24.0f));
// World-up is used to build camera directions and side-to-side movement.
const glm::vec3 worldUp(0.0f, 1.0f, 0.0f);



    // timeDiff and elapsedTime support frame-independent movement and animation.
    double timeDiff = 0.0, startFrameTime = 0.0, endFrameTime = 0.0;
    // Earth uses one texture for surface color and another for shininess.
    const GLuint diffuseTextureID = loadTexture("earth_daymap_2k.png");
    const GLuint specularTextureID = loadTexture("earth_specular_map_2k.png");
    const GLuint mercuryTextureID = createSolidTexture(150, 145, 135);
    const GLuint venusTextureID = createSolidTexture(220, 175, 105);
    const GLuint marsTextureID = createSolidTexture(190, 75, 45);
    const GLuint jupiterTextureID = createSolidTexture(205, 155, 105);
    const GLuint saturnTextureID = createSolidTexture(205, 185, 125);
    const GLuint uranusTextureID = createSolidTexture(130, 210, 220);
    const GLuint neptuneTextureID = createSolidTexture(65, 110, 220);

    struct Planet {
        // Each planet has a GPU texture and four rendering properties.
        GLuint texture;
        float orbitRadius;
        float scale;
        float orbitSpeed;
        float rotationSpeed;
    };
    // Value order is: texture, orbit radius, size, orbit speed, rotation speed.
    const std::vector<Planet> planets{
        {mercuryTextureID, 1.2f, 0.10f, 1.10f, 1.20f},
        {venusTextureID, 1.8f, 0.18f, 0.80f, 0.95f},
        {diffuseTextureID, 2.5f, 0.22f, 0.60f, 0.65f},
        {marsTextureID, 3.3f, 0.16f, 0.48f, 0.80f},
        {jupiterTextureID, 4.5f, 0.38f, 0.27f, 0.50f},
        {saturnTextureID, 5.7f, 0.32f, 0.20f, 0.45f},
        {uranusTextureID, 6.9f, 0.28f, 0.16f, 0.40f},
        {neptuneTextureID, 8.1f, 0.27f, 0.13f, 0.35f}
    };
    bool meshUsesLambertian = true;

    /* Loop until the user closes the window */
    while (!glfwWindowShouldClose(window))
    {
        endFrameTime = glfwGetTime();
        timeDiff = endFrameTime - startFrameTime;
        startFrameTime = glfwGetTime();

        // Clear the window's buffer (or clear the screen to our
        // background color)
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Get elapsed time for the star-twinkle animation.
        float elapsedTime = static_cast<float>(glfwGetTime());
        if (!comparisonMode) {
            // Draw the background without depth testing so it always fills the view.
            glDisable(GL_DEPTH_TEST);
            glDepthMask(GL_FALSE);
            backgroundShader.activate();
            glUniform2f(backgroundResolutionID,
                        static_cast<float>(fb_width),
                        static_cast<float>(fb_height));
            glUniform1f(backgroundTimeID, elapsedTime);
            glBindVertexArray(backgroundVAO);
            glDrawArrays(GL_TRIANGLES, 0, 6);
            glBindVertexArray(0);
            backgroundShader.deactivate();
            glDepthMask(GL_TRUE);
            glEnable(GL_DEPTH_TEST);
        }

        // Convert mouse yaw and pitch from degrees to radians for GLM.
        const float yaw = glm::radians(mouseLook.yaw);
        const float pitch = glm::radians(mouseLook.pitch);
        // Build the direction the camera is looking using yaw and pitch.
        const glm::vec3 cameraFront = glm::normalize(glm::vec3(
            std::cos(yaw) * std::cos(pitch),
            std::sin(pitch),
            std::sin(yaw) * std::cos(pitch)));
        // Cross(cameraFront, worldUp) gives the camera's side direction.
        const glm::vec3 cameraRight =
            glm::normalize(glm::cross(cameraFront, worldUp));
        // Cross(side, front) gives the corrected camera up direction.
        const glm::vec3 cameraUp =
            glm::normalize(glm::cross(cameraRight, cameraFront));
        // lookAt creates a view matrix from position, target, and up direction.
        glm::mat4 viewMatrix =
            glm::lookAt(m_pos, m_pos + cameraFront, cameraUp);
        // The fixed light position is used by all planet fragment calculations.
        glm::vec4 lightPosWorld = comparisonMode
            ? glm::vec4(-3.0f, 6.0f, 3.0f, 1.0f)
            : glm::vec4(0.0f, 0.0f, 10.0f, 1.0f);
        // The camera position is used to calculate view/specular highlights.
        glm::vec4 eyePosWorld(m_pos, 1.0f);
        glm::vec3 specularComponent(0.35f, 0.35f, 0.35f);
        float shininess = 32.0f;
        float lightIntensity = 1.4f;

        if (comparisonMode) {
            const glm::mat4 redModelMatrix =
                glm::translate(glm::mat4(1.0f),
                               glm::vec3(-1.0f, 0.0f, -4.0f)) *
                glm::scale(glm::mat4(1.0f), glm::vec3(2.0f / 3.0f));
            const glm::mat4 redNormalMatrix =
                glm::transpose(glm::inverse(redModelMatrix));
            lambertianMeshShader.activate();
            glUniformMatrix4fv(lambertianProjID, 1, GL_FALSE,
                               glm::value_ptr(projectionMatrix));
            glUniformMatrix4fv(lambertianViewID, 1, GL_FALSE,
                               glm::value_ptr(viewMatrix));
            glUniformMatrix4fv(lambertianModelID, 1, GL_FALSE,
                               glm::value_ptr(redModelMatrix));
            glUniformMatrix4fv(lambertianNormalMatrixID, 1, GL_FALSE,
                               glm::value_ptr(redNormalMatrix));
            glUniform4fv(lambertianLightPosID, 1,
                         glm::value_ptr(lightPosWorld));
            glUniform3f(lambertianDiffuseID, 0.8f, 0.15f, 0.1f);
            glUniform1f(lambertianIntensityID, 1.0f);
            glBindVertexArray(sphereVAO);
            glDrawArrays(GL_TRIANGLES, 0, sphereVertexCount);
            lambertianMeshShader.deactivate();

            const glm::mat4 blueModelMatrix =
                glm::translate(glm::mat4(1.0f),
                               glm::vec3(1.0f, 0.0f, -4.0f)) *
                glm::scale(glm::mat4(1.0f), glm::vec3(2.0f / 3.0f));
            const glm::mat4 blueNormalMatrix =
                glm::transpose(glm::inverse(blueModelMatrix));
            blinnPhongMeshShader.activate();
            glUniformMatrix4fv(blinnProjID, 1, GL_FALSE,
                               glm::value_ptr(projectionMatrix));
            glUniformMatrix4fv(blinnViewID, 1, GL_FALSE,
                               glm::value_ptr(viewMatrix));
            glUniformMatrix4fv(blinnModelID, 1, GL_FALSE,
                               glm::value_ptr(blueModelMatrix));
            glUniformMatrix4fv(blinnNormalMatrixID, 1, GL_FALSE,
                               glm::value_ptr(blueNormalMatrix));
            glUniform4fv(blinnLightPosID, 1,
                         glm::value_ptr(lightPosWorld));
            glUniform4fv(blinnEyePosID, 1,
                         glm::value_ptr(eyePosWorld));
            glUniform3f(blinnDiffuseID, 0.1f, 0.2f, 0.8f);
            glUniform3f(blinnSpecularID, 1.0f, 1.0f, 1.0f);
            glUniform1f(blinnShininessID, 32.0f);
            glUniform1f(blinnIntensityID, 1.0f);
            glDrawArrays(GL_TRIANGLES, 0, sphereVertexCount);
            blinnPhongMeshShader.deactivate();
            glBindVertexArray(0);
        } else {
        orbitShader.activate();
        // Send all orbit rings the projection and view used by the camera.
        glUniformMatrix4fv(orbitProjMatrixID, 1, GL_FALSE,
                           glm::value_ptr(projectionMatrix));
        glUniformMatrix4fv(orbitViewMatrixID, 1, GL_FALSE,
                           glm::value_ptr(viewMatrix));
        glUniform3f(orbitColorID, 0.35f, 0.42f, 0.68f);
        glBindVertexArray(orbitVAO);
        for (const Planet& planet : planets) {
            // Scale the unit circle in X and Y to this planet's orbit distance.
            const glm::mat4 orbitModelMatrix = glm::scale(
                glm::mat4(1.0f),
                glm::vec3(planet.orbitRadius, planet.orbitRadius, 1.0f));
            glUniformMatrix4fv(orbitModelMatrixID, 1, GL_FALSE,
                               glm::value_ptr(orbitModelMatrix));
            // LINE_LOOP connects the last point back to the first point.
            glDrawArrays(GL_LINE_LOOP, 0, orbitSegments);
        }
        glBindVertexArray(0);
        orbitShader.deactivate();

        sunShader.activate();
        // The Sun is only scaled to one third of the base sphere size.
        const glm::mat4 sunModelMatrix = glm::scale(
            glm::mat4(1.0f), glm::vec3(0.5f));
        const glm::mat4 sunNormalMatrix =
            glm::transpose(glm::inverse(sunModelMatrix));
        glUniformMatrix4fv(sunProjMatrixID, 1, GL_FALSE,
                           glm::value_ptr(projectionMatrix));
        glUniformMatrix4fv(sunViewMatrixID, 1, GL_FALSE,
                           glm::value_ptr(viewMatrix));
        glUniformMatrix4fv(sunModelMatrixID, 1, GL_FALSE,
                           glm::value_ptr(sunModelMatrix));
        glUniformMatrix4fv(sunNormalMatrixID, 1, GL_FALSE,
                           glm::value_ptr(sunNormalMatrix));
        glUniform3f(sunColorID, 1.0f, 0.48f, 0.08f);
        glBindVertexArray(sphereVAO);
        glDrawArrays(GL_TRIANGLES, 0, sphereVertexCount);
        glBindVertexArray(0);
        sunShader.deactivate();

        if (meshVertexCount > 0) {
            const glm::mat4 meshModelMatrix =
                glm::translate(glm::mat4(1.0f),
                               glm::vec3(-4.5f, -1.5f, -3.0f)) *
                glm::rotate(glm::mat4(1.0f),
                            elapsedTime * 0.25f,
                            glm::vec3(0.0f, 1.0f, 0.0f));
            const glm::mat4 meshNormalMatrix =
                glm::transpose(glm::inverse(meshModelMatrix));

            glBindVertexArray(meshVAO);
            if (meshUsesLambertian) {
                lambertianMeshShader.activate();
                glUniformMatrix4fv(lambertianProjID, 1, GL_FALSE,
                                   glm::value_ptr(projectionMatrix));
                glUniformMatrix4fv(lambertianViewID, 1, GL_FALSE,
                                   glm::value_ptr(viewMatrix));
                glUniformMatrix4fv(lambertianModelID, 1, GL_FALSE,
                                   glm::value_ptr(meshModelMatrix));
                glUniformMatrix4fv(lambertianNormalMatrixID, 1, GL_FALSE,
                                   glm::value_ptr(meshNormalMatrix));
                glUniform4fv(lambertianLightPosID, 1,
                             glm::value_ptr(lightPosWorld));
                glUniform3f(lambertianDiffuseID, 0.25f, 0.65f, 0.95f);
                glUniform1f(lambertianIntensityID, 1.4f);
                glDrawArrays(GL_TRIANGLES, 0, meshVertexCount);
                lambertianMeshShader.deactivate();
            } else {
                blinnPhongMeshShader.activate();
                glUniformMatrix4fv(blinnProjID, 1, GL_FALSE,
                                   glm::value_ptr(projectionMatrix));
                glUniformMatrix4fv(blinnViewID, 1, GL_FALSE,
                                   glm::value_ptr(viewMatrix));
                glUniformMatrix4fv(blinnModelID, 1, GL_FALSE,
                                   glm::value_ptr(meshModelMatrix));
                glUniformMatrix4fv(blinnNormalMatrixID, 1, GL_FALSE,
                                   glm::value_ptr(meshNormalMatrix));
                glUniform4fv(blinnLightPosID, 1,
                             glm::value_ptr(lightPosWorld));
                glUniform4fv(blinnEyePosID, 1,
                             glm::value_ptr(eyePosWorld));
                glUniform3f(blinnDiffuseID, 0.25f, 0.65f, 0.95f);
                glUniform3f(blinnSpecularID, 1.0f, 1.0f, 1.0f);
                glUniform1f(blinnShininessID, 64.0f);
                glUniform1f(blinnIntensityID, 1.4f);
                glDrawArrays(GL_TRIANGLES, 0, meshVertexCount);
                blinnPhongMeshShader.deactivate();
            }
            glBindVertexArray(0);
        }

        // Activate the Blinn-Phong planet shader.
        shader.activate();
        glUniformMatrix4fv(projMatrixID, 1, GL_FALSE,
                           glm::value_ptr(projectionMatrix));
        glUniformMatrix4fv(viewMatrixID, 1, GL_FALSE,
                           glm::value_ptr(viewMatrix));
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, specularTextureID);
        glUniform1i(specularSamplerID, 1);
        glUniform4fv(lightPosWorldID, 1, glm::value_ptr(lightPosWorld));
        glUniform4fv(eyePosWorldID, 1, glm::value_ptr(eyePosWorld));
        glUniform3fv(specularComponentID, 1,
                     glm::value_ptr(specularComponent));
        glUniform1f(shininessID, shininess);
        glUniform1f(lightIntensityID, lightIntensity);
        glBindVertexArray(sphereVAO);

        for (std::size_t i = 0; i < planets.size(); ++i) {
            const Planet& planet = planets[i];
            // Add a starting offset so planets begin at different orbit angles.
            const float angle =
                elapsedTime * planet.orbitSpeed +
                static_cast<float>(i) * 0.8f;
            // Cosine gives horizontal position and sine gives depth position.
            const glm::vec3 position(
                planet.orbitRadius * std::cos(angle),
                planet.orbitRadius * std::sin(angle),
                0.0f);
            // Model matrix 1: move this planet to its orbit position.
            glm::mat4 planetModelMatrix =
                glm::translate(glm::mat4(1.0f), position);
            // Model matrix 2: rotate the planet around its own Y axis.
            planetModelMatrix = glm::rotate(
                planetModelMatrix, elapsedTime * planet.rotationSpeed,
                glm::vec3(0.0f, 1.0f, 0.0f));
            // Model matrix 3: scale the shared sphere to planet size.
            planetModelMatrix = glm::scale(
                planetModelMatrix, glm::vec3(planet.scale));
            // This matrix keeps normals correct after model transformations.
            const glm::mat4 planetNormalMatrix =
                glm::transpose(glm::inverse(planetModelMatrix));

            // Bind this planet's color texture and send it to texture unit 0.
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, planet.texture);
            glUniform1i(diffuseSamplerID, 0);
            glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE,
                               glm::value_ptr(planetModelMatrix));
            glUniformMatrix4fv(normalMatrixID, 1, GL_FALSE,
                               glm::value_ptr(planetNormalMatrix));
            // Draw every sphere triangle using the planet-specific model matrix.
            glDrawArrays(GL_TRIANGLES, 0, sphereVertexCount);
        }
        glBindVertexArray(0);
        shader.deactivate();
        }

        // Swap the displayed back buffer with the newly rendered front buffer.
        if (!capturePath.empty()) {
            std::vector<unsigned char> pixels(
                static_cast<std::size_t>(fb_width) * fb_height * 3);
            glReadBuffer(GL_BACK);
            glReadPixels(0, 0, fb_width, fb_height, GL_RGB,
                         GL_UNSIGNED_BYTE, pixels.data());
            png::image<png::rgb_pixel> image(fb_width, fb_height);
            for (int y = 0; y < fb_height; ++y) {
                for (int x = 0; x < fb_width; ++x) {
                    const std::size_t offset =
                        (static_cast<std::size_t>(y) * fb_width + x) * 3;
                    image[fb_height - 1 - y][x] = png::rgb_pixel(
                        pixels[offset], pixels[offset + 1], pixels[offset + 2]);
                }
            }
            image.write(capturePath);
            std::cout << "Saved rasterizer capture: " << capturePath
                      << std::endl;
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
        glfwSwapBuffers(window);

        // Read window, mouse, and keyboard events before the next frame.
        glfwPollEvents();

        // Frame time tells us how much real time passed since the last frame.
        float deltaTime = static_cast<float>(timeDiff);
        // A large frame gap is limited so a slow frame cannot jump the camera.
        if (deltaTime > 0.05f) {
            deltaTime = 0.05f;
        }

        // Remove vertical camera direction for left/right and forward movement.
        glm::vec3 horizontalForward(cameraFront.x, 0.0f, cameraFront.z);
        if (glm::length(horizontalForward) > 0.0f) {
            horizontalForward = glm::normalize(horizontalForward);
        }
        const glm::vec3 horizontalRight =
            glm::normalize(glm::cross(horizontalForward, worldUp));

        // This vector accumulates every pressed movement key.
        glm::vec3 movementDirection(0.0f);
        // W moves in the positive Y/world-up direction.
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
            movementDirection += worldUp;
        }
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
            movementDirection -= worldUp;
        }
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
            movementDirection -= horizontalRight;
        }
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
            movementDirection += horizontalRight;
        }
        // Q moves toward the direction the camera is facing.
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) {
            movementDirection += cameraFront;
        }
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) {
            movementDirection -= cameraFront;
        }
        // Normalize the combined direction so diagonal movement is not faster.
        if (glm::length(movementDirection) > 0.0f) {
            // Left Shift is a fast-movement mode.
            const float moveSpeed =
                glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS
                    ? 7.5f
                    : 4.5f;
            m_pos += glm::normalize(movementDirection) * moveSpeed *
                     deltaTime;
        }

        if (glfwGetKey( window, GLFW_KEY_T ) == GLFW_PRESS) {
            std::cout << "fps: " << 1.0/timeDiff << std::endl;
        }
        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) {
            meshUsesLambertian = true;
        }
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) {
            meshUsesLambertian = false;
        }
        if (glfwGetKey( window, GLFW_KEY_ESCAPE ) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, 1);
        }
    }
  
    glfwTerminate();
    return 0;
}
