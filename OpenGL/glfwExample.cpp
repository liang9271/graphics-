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

int main(void)
{

    GLuint sphereVBO;
    GLuint sphereVAO;
    GLuint atlasVBO;
    GLuint atlasVAO;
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
    glClearColor(0.25f, 0.25f, 0.25f, 1.0f);

    int fb_width, fb_height;
    glfwGetFramebufferSize(window, &fb_width, &fb_height);
    glViewport(0, 0, fb_width, fb_height);

    // The orthographic box is centered on the origin.
    float halfWidth = 15.0f / 2.0f;
    float halfHeight = halfWidth / aspectRatio;
    float near = 5.0f;
    float far = -5.0f;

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

    std::vector<float> atlasVertices{
        -0.9f, -0.9f,  0.0f,  0.0f, 0.0f, 1.0f,  0.0f, 0.5f,
         0.9f, -0.9f,  0.0f,  0.0f, 0.0f, 1.0f,  0.5f, 0.5f,
         0.9f,  0.9f,  0.0f,  0.0f, 0.0f, 1.0f,  0.5f, 1.0f,
        -0.9f, -0.9f,  0.0f,  0.0f, 0.0f, 1.0f,  0.0f, 0.5f,
         0.9f,  0.9f,  0.0f,  0.0f, 0.0f, 1.0f,  0.5f, 1.0f,
        -0.9f,  0.9f,  0.0f,  0.0f, 0.0f, 1.0f,  0.0f, 1.0f,

         0.9f, -0.9f,  0.0f,  1.0f, 0.0f, 0.0f,  0.5f, 0.5f,
         0.9f, -0.9f, -1.8f,  1.0f, 0.0f, 0.0f,  1.0f, 0.5f,
         0.9f,  0.9f, -1.8f,  1.0f, 0.0f, 0.0f,  1.0f, 1.0f,
         0.9f, -0.9f,  0.0f,  1.0f, 0.0f, 0.0f,  0.5f, 0.5f,
         0.9f,  0.9f, -1.8f,  1.0f, 0.0f, 0.0f,  1.0f, 1.0f,
         0.9f,  0.9f,  0.0f,  1.0f, 0.0f, 0.0f,  0.5f, 1.0f
    };
    const GLsizei atlasVertexCount =
        static_cast<GLsizei>(atlasVertices.size() / 8);
    const GLsizeiptr atlasBufferSize =
        static_cast<GLsizeiptr>(atlasVertices.size() * sizeof(float));

    glGenBuffers(1, &atlasVBO);
    glBindBuffer(GL_ARRAY_BUFFER, atlasVBO);
    glBufferData(GL_ARRAY_BUFFER, atlasBufferSize, atlasVertices.data(),
                 GL_STATIC_DRAW);
    glGenVertexArrays(1, &atlasVAO);
    glBindVertexArray(atlasVAO);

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

sphereVertices.clear();
atlasVertices.clear();

// Create a shader using my GLSLObject class                                                            
sivelab::GLSLObject shader;
shader.addShader("vertexShader_withMatrixTransformation.glsl",
                 sivelab::GLSLObject::VERTEX_SHADER);
shader.addShader("fragmentShader_blinnPhongTexture.glsl",
                 sivelab::GLSLObject::FRAGMENT_SHADER);
shader.createProgram();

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


glm::vec3 m_pos(0.0f, 0.0f, 10.0f);
glm::vec3 m_viewDir(0.0f, 0.0f, -1.0f);

glm::vec3 m_U(1.0f, 0.0f, 0.0f);
glm::vec3 m_V(0.0f, 1.0f, 0.0f);
glm::vec3 m_W(0.0f, 0.0f, 1.0f);



    double timeDiff = 0.0, startFrameTime = 0.0, endFrameTime = 0.0;
    const GLuint diffuseTextureID = loadTexture("earth_daymap_2k.png");
    const GLuint specularTextureID = loadTexture("earth_specular_map_2k.png");
    const GLuint atlasTextureID = loadTexture("textureAtlas.png");

    /* Loop until the user closes the window */
    while (!glfwWindowShouldClose(window))
    {
        endFrameTime = glfwGetTime();
        timeDiff = endFrameTime - startFrameTime;
        startFrameTime = glfwGetTime();

        // Clear the window's buffer (or clear the screen to our
        // background color)
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 viewMatrix = glm::lookAt(m_pos, m_pos - m_W, m_V);
        float elapsedTime = static_cast<float>(glfwGetTime());
        glm::mat4 sphereModelMatrix = glm::translate(
            glm::mat4(1.0f), glm::vec3(-2.1f, 0.0f, 0.0f));
        sphereModelMatrix = glm::rotate(
            sphereModelMatrix, elapsedTime * glm::radians(20.0f),
            glm::vec3(0.0f, 1.0f, 0.0f));
        const glm::mat4 sphereNormalMatrix =
            glm::transpose(glm::inverse(sphereModelMatrix));
        glm::vec4 lightPosWorld(5.0f, 5.0f, 10.0f, 1.0f);
        glm::vec4 eyePosWorld(m_pos, 1.0f);
        glm::vec3 specularComponent(0.35f, 0.35f, 0.35f);
        float shininess = 32.0f;
        float lightIntensity = 1.4f;

        shader.activate();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, diffuseTextureID);
        glUniform1i(diffuseSamplerID, 0);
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
        
        glUniformMatrix4fv(projMatrixID, 1, GL_FALSE,
                           glm::value_ptr(projectionMatrix));
        glUniformMatrix4fv(viewMatrixID, 1, GL_FALSE,
                           glm::value_ptr(viewMatrix));

        glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE,
                           glm::value_ptr(sphereModelMatrix));
        glUniformMatrix4fv(normalMatrixID, 1, GL_FALSE,
                           glm::value_ptr(sphereNormalMatrix));
        glDrawArrays(GL_TRIANGLES, 0, sphereVertexCount);

        const glm::mat4 atlasModelMatrix = glm::translate(
            glm::mat4(1.0f), glm::vec3(2.1f, 0.0f, 0.0f)) *
            glm::rotate(glm::mat4(1.0f), glm::radians(-45.0f),
                        glm::vec3(0.0f, 1.0f, 0.0f));
        const glm::mat4 atlasNormalMatrix =
            glm::transpose(glm::inverse(atlasModelMatrix));
        const glm::vec3 noSpecular(0.0f);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, atlasTextureID);
        glUniform1i(diffuseSamplerID, 0);
        glUniform3fv(specularComponentID, 1, glm::value_ptr(noSpecular));
        glBindVertexArray(atlasVAO);
        glUniformMatrix4fv(modelMatrixID, 1, GL_FALSE,
                           glm::value_ptr(atlasModelMatrix));
        glUniformMatrix4fv(normalMatrixID, 1, GL_FALSE,
                           glm::value_ptr(atlasNormalMatrix));
        glDrawArrays(GL_TRIANGLES, 0, atlasVertexCount);
        glBindVertexArray(0);
        shader.deactivate();    

        // Swap the front and back buffers
        glfwSwapBuffers(window);

        /* Poll for and process events */
        glfwPollEvents();

        float moveRatePerFrame = 0.05f;
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
            m_pos += -m_W * moveRatePerFrame;
        } else if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
            m_pos -= m_U * moveRatePerFrame;
        } else if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
            m_pos += m_W * moveRatePerFrame;
        } else if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
            m_pos += m_U * moveRatePerFrame;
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
