#include <cstdlib>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#define GLM_FORCE_RADIANS
#include "glm/glm.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "GLSL.h"
#include "png++/png.hpp"

int CheckGLErrors(const char *s)
{
    int errCount = 0;
    return errCount;
}

GLuint loadTexture(const std::string& filename)
{
    std::cout << "Reading texture map data from file: " << filename << std::endl;
    png::image<png::rgb_pixel> image(filename);
    const size_t width = image.get_width();
    const size_t height = image.get_height();
    std::vector<png::byte> pixels(width * height * 3);

    size_t index = 0;
    for (size_t row = 0; row < height; ++row) {
        for (size_t col = 0; col < width; ++col) {
            const png::rgb_pixel pixel = image[height - row - 1][col];
            pixels[index++] = pixel.red;
            pixels[index++] = pixel.green;
            pixels[index++] = pixel.blue;
        }
    }

    GLuint textureID = 0;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8,
                 static_cast<GLsizei>(width), static_cast<GLsizei>(height), 0,
                 GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glBindTexture(GL_TEXTURE_2D, 0);
    return textureID;
}

GLuint createSolidTexture(unsigned char red, unsigned char green,
                          unsigned char blue)
{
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
    bool firstMouse = true;
    double lastX = 0.0;
    double lastY = 0.0;
    float yaw = -90.0f;
    float pitch = 0.0f;
};

void handleMouseMovement(GLFWwindow* window, double xPosition,
                         double yPosition)
{
    auto* mouseLook =
        static_cast<MouseLookState*>(glfwGetWindowUserPointer(window));
    if (mouseLook == nullptr) {
        return;
    }

    if (mouseLook->firstMouse) {
        mouseLook->lastX = xPosition;
        mouseLook->lastY = yPosition;
        mouseLook->firstMouse = false;
        return;
    }

    constexpr float sensitivity = 0.1f;
    mouseLook->yaw +=
        static_cast<float>(xPosition - mouseLook->lastX) * sensitivity;
    mouseLook->pitch +=
        static_cast<float>(mouseLook->lastY - yPosition) * sensitivity;
    mouseLook->lastX = xPosition;
    mouseLook->lastY = yPosition;

    if (mouseLook->pitch > 89.0f) {
        mouseLook->pitch = 89.0f;
    } else if (mouseLook->pitch < -89.0f) {
        mouseLook->pitch = -89.0f;
    }
}

int main(void)
{

    GLuint sphereVBO;
    GLuint sphereVAO;
    GLuint backgroundVBO;
    GLuint backgroundVAO;
    GLuint orbitVBO;
    GLuint orbitVAO;
    /* Initialize the library */
    if (!glfwInit()) {
        exit (-1);
    }
    // throw std::runtime_error("Error! initialization of glfw failed!");

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    /* Create a windowed mode window and its OpenGL context */
    int winWidth = 1000;
    float aspectRatio = 1.0; // 16.0 / 9.0; // winWidth / (float)winHeight;
    int winHeight = winWidth / aspectRatio;
    
    GLFWwindow* window = glfwCreateWindow(winWidth, winHeight, "GLFW Example", NULL, NULL);
    if (!window) {
        std::cerr << "GLFW did not create a window!" << std::endl;
        
        glfwTerminate();
        return -1;
    }
    /* Make the window's context current */
    glfwMakeContextCurrent(window);
    MouseLookState mouseLook;
    glfwSetWindowUserPointer(window, &mouseLook);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(window, handleMouseMovement);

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

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glClearColor(0.015f, 0.012f, 0.055f, 1.0f);

    int fb_width, fb_height;
    glfwGetFramebufferSize(window, &fb_width, &fb_height);
    glViewport(0, 0, fb_width, fb_height);

    glm::mat4 projectionMatrix = glm::perspective(
        glm::radians(45.0f), aspectRatio, 0.1f, 100.0f);

    GLint major_version;
    glGetIntegerv(GL_MAJOR_VERSION, &major_version);
    std::cout << "GL_MAJOR_VERSION: " << major_version << std::endl;

    constexpr unsigned int latitudeSegments = 32;
    constexpr unsigned int longitudeSegments = 64;
    constexpr float sphereRadius = 1.5f;
    constexpr float pi = 3.14159265358979323846f;
    std::vector<float> sphereVertices;
    sphereVertices.reserve(latitudeSegments * longitudeSegments * 6 * 8);

    const auto appendSphereVertex = [&](unsigned int latitude,
                                        unsigned int longitude) {
        const float u = static_cast<float>(longitude) / longitudeSegments;
        const float v = 1.0f -
                        static_cast<float>(latitude) / latitudeSegments;
        const float theta = pi * static_cast<float>(latitude) /
                            latitudeSegments;
        const float phi = 2.0f * pi * u;
        const glm::vec3 normal(std::sin(theta) * std::cos(phi),
                               std::cos(theta),
                               std::sin(theta) * std::sin(phi));
        const glm::vec3 position = sphereRadius * normal;

        sphereVertices.insert(sphereVertices.end(), {
            position.x, position.y, position.z,
            normal.x, normal.y, normal.z,
            u, v
        });
    };

    for (unsigned int latitude = 0; latitude < latitudeSegments; ++latitude) {
        for (unsigned int longitude = 0; longitude < longitudeSegments;
             ++longitude) {
            appendSphereVertex(latitude, longitude);
            appendSphereVertex(latitude + 1, longitude + 1);
            appendSphereVertex(latitude + 1, longitude);
            appendSphereVertex(latitude, longitude);
            appendSphereVertex(latitude, longitude + 1);
            appendSphereVertex(latitude + 1, longitude + 1);
        }
    }

    const GLsizei sphereVertexCount =
        static_cast<GLsizei>(sphereVertices.size() / 8);
    const GLsizeiptr vertexBufferSize =
        static_cast<GLsizeiptr>(sphereVertices.size() * sizeof(float));

    glGenBuffers(1, &sphereVBO);
    glBindBuffer(GL_ARRAY_BUFFER, sphereVBO);
    glBufferData(GL_ARRAY_BUFFER, vertexBufferSize, sphereVertices.data(),
                 GL_STATIC_DRAW);

    glGenVertexArrays(1, &sphereVAO);
    glBindVertexArray(sphereVAO);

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

        std::vector<float> backgroundVertices{
            -1.0f, -1.0f,
             1.0f, -1.0f,
             1.0f,  1.0f,
            -1.0f, -1.0f,
             1.0f,  1.0f,
            -1.0f,  1.0f
        };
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

    constexpr GLsizei orbitSegments = 128;
    std::vector<float> orbitVertices;
    orbitVertices.reserve(orbitSegments * 3);
    for (GLsizei i = 0; i < orbitSegments; ++i) {
        const float angle = 2.0f * pi * static_cast<float>(i) /
                            static_cast<float>(orbitSegments);
        orbitVertices.push_back(std::cos(angle));
        orbitVertices.push_back(std::sin(angle));
        orbitVertices.push_back(0.0f);
    }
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

// Create a shader using my GLSLObject class                                                            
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


glm::vec3 m_pos(0.0f, 0.0f, 17.0f);
const glm::vec3 worldUp(0.0f, 1.0f, 0.0f);



    double timeDiff = 0.0, startFrameTime = 0.0, endFrameTime = 0.0;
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
        GLuint texture;
        float orbitRadius;
        float scale;
        float orbitSpeed;
        float rotationSpeed;
    };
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
        // Draw the background without depth testing so it always fills the view.
        glDisable(GL_DEPTH_TEST);
        // Prevent this screen-sized rectangle from changing the depth buffer.
        glDepthMask(GL_FALSE);
        // Make the background program active on the GPU.
        backgroundShader.activate();
        // Send the current framebuffer dimensions to the fragment shader.
        glUniform2f(backgroundResolutionID,
                    static_cast<float>(fb_width),
                    static_cast<float>(fb_height));
        // Send elapsed time so the stars can twinkle.
        glUniform1f(backgroundTimeID, elapsedTime);
        // Select the VAO containing the six corners of the full-screen quad.
        glBindVertexArray(backgroundVAO);
        // Rasterize the two triangles; the fragment shader colors their pixels.
        glDrawArrays(GL_TRIANGLES, 0, 6);
        // Stop using the background quad and shader before drawing the scene.
        glBindVertexArray(0);
        backgroundShader.deactivate();
        // Restore depth writes and testing for the 3D planets.
        glDepthMask(GL_TRUE);
        glEnable(GL_DEPTH_TEST);

        const float yaw = glm::radians(mouseLook.yaw);
        const float pitch = glm::radians(mouseLook.pitch);
        const glm::vec3 cameraFront = glm::normalize(glm::vec3(
            std::cos(yaw) * std::cos(pitch),
            std::sin(pitch),
            std::sin(yaw) * std::cos(pitch)));
        const glm::vec3 cameraRight =
            glm::normalize(glm::cross(cameraFront, worldUp));
        const glm::vec3 cameraUp =
            glm::normalize(glm::cross(cameraRight, cameraFront));
        glm::mat4 viewMatrix =
            glm::lookAt(m_pos, m_pos + cameraFront, cameraUp);
        glm::vec4 lightPosWorld(0.0f, 0.0f, 10.0f, 1.0f);
        glm::vec4 eyePosWorld(m_pos, 1.0f);
        glm::vec3 specularComponent(0.35f, 0.35f, 0.35f);
        float shininess = 32.0f;
        float lightIntensity = 1.4f;

        orbitShader.activate();
        glUniformMatrix4fv(orbitProjMatrixID, 1, GL_FALSE,
                           glm::value_ptr(projectionMatrix));
        glUniformMatrix4fv(orbitViewMatrixID, 1, GL_FALSE,
                           glm::value_ptr(viewMatrix));
        glUniform3f(orbitColorID, 0.35f, 0.42f, 0.68f);
        glBindVertexArray(orbitVAO);
        for (const Planet& planet : planets) {
            const glm::mat4 orbitModelMatrix = glm::scale(
                glm::mat4(1.0f),
                glm::vec3(planet.orbitRadius, planet.orbitRadius, 1.0f));
            glUniformMatrix4fv(orbitModelMatrixID, 1, GL_FALSE,
                               glm::value_ptr(orbitModelMatrix));
            glDrawArrays(GL_LINE_LOOP, 0, orbitSegments);
        }
        glBindVertexArray(0);
        orbitShader.deactivate();

        sunShader.activate();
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
            const float angle =
                elapsedTime * planet.orbitSpeed +
                static_cast<float>(i) * 0.8f;
            const glm::vec3 position(
                planet.orbitRadius * std::cos(angle),
                planet.orbitRadius * std::sin(angle),
                0.0f);
            glm::mat4 planetModelMatrix =
                glm::translate(glm::mat4(1.0f), position);
            planetModelMatrix = glm::rotate(
                planetModelMatrix, elapsedTime * planet.rotationSpeed,
                glm::vec3(0.0f, 1.0f, 0.0f));
            planetModelMatrix = glm::scale(
                planetModelMatrix, glm::vec3(planet.scale));
            const glm::mat4 planetNormalMatrix =
                glm::transpose(glm::inverse(planetModelMatrix));

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, planet.texture);
            glUniform1i(diffuseSamplerID, 0);
            glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE,
                               glm::value_ptr(planetModelMatrix));
            glUniformMatrix4fv(normalMatrixID, 1, GL_FALSE,
                               glm::value_ptr(planetNormalMatrix));
            glDrawArrays(GL_TRIANGLES, 0, sphereVertexCount);
        }
        glBindVertexArray(0);
        shader.deactivate();

        // Swap the front and back buffers
        glfwSwapBuffers(window);

        /* Poll for and process events */
        glfwPollEvents();

        float deltaTime = static_cast<float>(timeDiff);
        if (deltaTime > 0.05f) {
            deltaTime = 0.05f;
        }

        glm::vec3 horizontalForward(cameraFront.x, 0.0f, cameraFront.z);
        if (glm::length(horizontalForward) > 0.0f) {
            horizontalForward = glm::normalize(horizontalForward);
        }
        const glm::vec3 horizontalRight =
            glm::normalize(glm::cross(horizontalForward, worldUp));

        glm::vec3 movementDirection(0.0f);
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
        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) {
            movementDirection += cameraFront;
        }
        if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) {
            movementDirection -= cameraFront;
        }
        if (glm::length(movementDirection) > 0.0f) {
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
        if (glfwGetKey( window, GLFW_KEY_ESCAPE ) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, 1);
        }
    }
  
    glfwTerminate();
    return 0;
}
