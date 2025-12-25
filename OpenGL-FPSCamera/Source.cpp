#include <iostream>
#include <fstream>
#include <sstream>
#include <gl/glew/glew.h>
#include <SFML/Graphics.hpp>
#include <SFML/OpenGL.hpp>
#include <gl/glm/glm.hpp>
#include <gl/glm/gtc/matrix_transform.hpp>
#include <gl/glm/gtc/type_ptr.hpp>
#include <cmath>

using namespace std;

const GLint WIDTH = 800, HEIGHT = 800;

// Camera variables
glm::vec3 cameraPos = glm::vec3(0.0f, 0.0f, 60.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

// Mouse variables
float lastX = WIDTH / 2.0f;
float lastY = HEIGHT / 2.0f;
float yaw = -90.0f;    // Start facing -Z
float pitch = 0.0f;
bool firstMouse = true;
float sensitivity = 0.005f;

// Movement speed
float cameraSpeed = 2.5f;

// Timing
sf::Clock deltaClock;
float deltaTime = 0.0f;

// Cube vertices with colors
float vertices[] = {
    // Positions          // Colors (each face has single color)
    // Front face (red)
    -0.15f, -0.15f,  0.15f,  1.0f, 0.0f, 0.0f,
     0.15f, -0.15f,  0.15f,  1.0f, 0.0f, 0.0f,
     0.15f,  0.15f,  0.15f,  1.0f, 0.0f, 0.0f,
     0.15f,  0.15f,  0.15f,  1.0f, 0.0f, 0.0f,
    -0.15f,  0.15f,  0.15f,  1.0f, 0.0f, 0.0f,
    -0.15f, -0.15f,  0.15f,  1.0f, 0.0f, 0.0f,

    // Back face (green)
    -0.15f, -0.15f, -0.15f,  0.0f, 1.0f, 0.0f,
     0.15f, -0.15f, -0.15f,  0.0f, 1.0f, 0.0f,
     0.15f,  0.15f, -0.15f,  0.0f, 1.0f, 0.0f,
     0.15f,  0.15f, -0.15f,  0.0f, 1.0f, 0.0f,
    -0.15f,  0.15f, -0.15f,  0.0f, 1.0f, 0.0f,
    -0.15f, -0.15f, -0.15f,  0.0f, 1.0f, 0.0f,

    // Top face (blue)
    -0.15f,  0.15f, -0.15f,  0.0f, 0.0f, 1.0f,
     0.15f,  0.15f, -0.15f,  0.0f, 0.0f, 1.0f,
     0.15f,  0.15f,  0.15f,  0.0f, 0.0f, 1.0f,
     0.15f,  0.15f,  0.15f,  0.0f, 0.0f, 1.0f,
    -0.15f,  0.15f,  0.15f,  0.0f, 0.0f, 1.0f,
    -0.15f,  0.15f, -0.15f,  0.0f, 0.0f, 1.0f,

    // Bottom face (yellow)
    -0.15f, -0.15f, -0.15f,  1.0f, 1.0f, 0.0f,
     0.15f, -0.15f, -0.15f,  1.0f, 1.0f, 0.0f,
     0.15f, -0.15f,  0.15f,  1.0f, 1.0f, 0.0f,
     0.15f, -0.15f,  0.15f,  1.0f, 1.0f, 0.0f,
    -0.15f, -0.15f,  0.15f,  1.0f, 1.0f, 0.0f,
    -0.15f, -0.15f, -0.15f,  1.0f, 1.0f, 0.0f,

    // Right face (purple)
     0.15f, -0.15f, -0.15f,  1.0f, 0.0f, 1.0f,
     0.15f,  0.15f, -0.15f,  1.0f, 0.0f, 1.0f,
     0.15f,  0.15f,  0.15f,  1.0f, 0.0f, 1.0f,
     0.15f,  0.15f,  0.15f,  1.0f, 0.0f, 1.0f,
     0.15f, -0.15f,  0.15f,  1.0f, 0.0f, 1.0f,
     0.15f, -0.15f, -0.15f,  1.0f, 0.0f, 1.0f,

     // Left face (cyan)
     -0.15f, -0.15f, -0.15f,  0.0f, 1.0f, 1.0f,
     -0.15f,  0.15f, -0.15f,  0.0f, 1.0f, 1.0f,
     -0.15f,  0.15f,  0.15f,  0.0f, 1.0f, 1.0f,
     -0.15f,  0.15f,  0.15f,  0.0f, 1.0f, 1.0f,
     -0.15f, -0.15f,  0.15f,  0.0f, 1.0f, 1.0f,
     -0.15f, -0.15f, -0.15f,  0.0f, 1.0f, 1.0f
};

// OpenGL objects
unsigned int VBO, VAO;
unsigned int shaderProgram;

// Function prototypes
void processKeyboard(sf::Window& window);
void mouseCallback(sf::Window& window, float xpos, float ypos);
void updateCameraVectors();
unsigned int createShaderProgram();
string loadShaderFromFile(const string& filePath);

int Init()
{
    GLenum err = glewInit();
    if (err != GLEW_OK)
    {
        cout << "Error initializing GLEW" << endl;
        return 1;
    }

    // Enable depth testing
    glEnable(GL_DEPTH_TEST);

    // Create shader program
    shaderProgram = createShaderProgram();
    if (shaderProgram == 0) return 1;

    // Generate buffers
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    // Bind VAO
    glBindVertexArray(VAO);

    // Bind and set VBO
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // Position attribute
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Color attribute
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Unbind
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);

    return 0;
}

string loadShaderFromFile(const string& filePath)
{
    string shaderCode;
    ifstream shaderFile;

    // Ensure ifstream objects can throw exceptions
    shaderFile.exceptions(ifstream::failbit | ifstream::badbit);

    try
    {
        shaderFile.open(filePath);
        stringstream shaderStream;

        // Read file's buffer contents into streams
        shaderStream << shaderFile.rdbuf();

        // Close file handler
        shaderFile.close();

        // Convert stream into string
        shaderCode = shaderStream.str();
    }
    catch (ifstream::failure& e)
    {
        cout << "ERROR::SHADER::FILE_NOT_SUCCESSFULLY_READ: " << filePath << endl;
        return "";
    }

    return shaderCode;
}

unsigned int createShaderProgram()
{
    // Load shaders from files
    string vertexCode = loadShaderFromFile("VS.glsl");
    string fragmentCode = loadShaderFromFile("FS.glsl");

    if (vertexCode.empty() || fragmentCode.empty())
    {
        cout << "Failed to load shader files. Make sure VS.glsl and FS.glsl are in the same directory." << endl;
        return 0;
    }

    const char* vertexShaderSource = vertexCode.c_str();
    const char* fragmentShaderSource = fragmentCode.c_str();

    // Vertex shader
    unsigned int vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    // Check compilation
    int success;
    char infoLog[512];
    glGetShaderiv(vertexShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vertexShader, 512, NULL, infoLog);
        cout << "Vertex shader compilation failed:\n" << infoLog << endl;
        return 0;
    }

    // Fragment shader
    unsigned int fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    glGetShaderiv(fragmentShader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(fragmentShader, 512, NULL, infoLog);
        cout << "Fragment shader compilation failed:\n" << infoLog << endl;
        return 0;
    }

    // Shader program
    unsigned int program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(program, 512, NULL, infoLog);
        cout << "Shader program linking failed:\n" << infoLog << endl;
        return 0;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return program;
}

void processKeyboard(sf::Window& window)
{
    float currentSpeed = cameraSpeed * deltaTime;

    if (sf::Keyboard::isKeyPressed(sf::Keyboard::W))
        cameraPos += currentSpeed * cameraFront;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::S))
        cameraPos -= currentSpeed * cameraFront;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::A))
        cameraPos -= glm::normalize(glm::cross(cameraFront, cameraUp)) * currentSpeed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::D))
        cameraPos += glm::normalize(glm::cross(cameraFront, cameraUp)) * currentSpeed;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Space))
        cameraPos += currentSpeed * cameraUp;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::LShift))
        cameraPos -= currentSpeed * cameraUp;

    // Speed control
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Up))
        cameraSpeed = min(cameraSpeed + 1.0f, 10.0f);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down))
        cameraSpeed = max(cameraSpeed - 1.0f, 0.1f);

    // Reset camera
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::R))
    {
        cameraPos = glm::vec3(0.0f, 0.0f, 60.0f);
        cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
        cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);
        yaw = -90.0f;
        pitch = 0.0f;
        updateCameraVectors();
    }
}

void mouseCallback(sf::Window& window, float xpos, float ypos)
{
    // Center of the window
    float centerX = WIDTH / 2.0f;
    float centerY = HEIGHT / 2.0f;

    // Calculate offset from center
    float xoffset = xpos - centerX;
    float yoffset = centerY - ypos; // Reversed since y-coordinates go from bottom to top

    // Reset mouse to center
    sf::Mouse::setPosition(sf::Vector2i(centerX, centerY), window);

    // Apply sensitivity
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    // Constrain pitch
    if (pitch > 89.0f)
        pitch = 89.0f;
    if (pitch < -89.0f)
        pitch = -89.0f;

    updateCameraVectors();
}

void updateCameraVectors()
{
    // Calculate new front vector
    glm::vec3 front;
    front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    front.y = sin(glm::radians(pitch));
    front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    cameraFront = glm::normalize(front);
}

void Render()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Use shader
    glUseProgram(shaderProgram);

    // Create transformations
    glm::mat4 model = glm::mat4(1.0f);
    model = glm::rotate(model, (float)sf::Time().asSeconds() * 0.5f, glm::vec3(0.5f, 1.0f, 0.0f));

    glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);

    glm::mat4 projection = glm::perspective(glm::radians(70.0f), (float)WIDTH / (float)HEIGHT, 0.1f, 1000.0f);

    // Get uniform locations
    unsigned int modelLoc = glGetUniformLocation(shaderProgram, "model");
    unsigned int viewLoc = glGetUniformLocation(shaderProgram, "view");
    unsigned int projectionLoc = glGetUniformLocation(shaderProgram, "projection");

    // Pass matrices to shader
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

    // Draw cube
    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);
}

void Update()
{
    deltaTime = deltaClock.restart().asSeconds();
}

int main()
{
    sf::ContextSettings context;
    context.depthBits = 24;
    context.stencilBits = 8;
    context.antialiasingLevel = 4;
    context.majorVersion = 3;
    context.minorVersion = 3;

    sf::Window window(sf::VideoMode(WIDTH, HEIGHT), "FPS Camera - OpenGL", sf::Style::Close, context);
    window.setVerticalSyncEnabled(true);

    // Hide mouse cursor
    window.setMouseCursorVisible(false);

    // Center mouse position at start
    sf::Mouse::setPosition(sf::Vector2i(WIDTH / 2, HEIGHT / 2), window);

    if (Init()) return 1;

    // Disable key repeat for better control
    window.setKeyRepeatEnabled(false);

    while (window.isOpen())
    {
        sf::Event event;
        while (window.pollEvent(event))
        {
            switch (event.type)
            {
            case sf::Event::Closed:
                window.close();
                break;

            case sf::Event::KeyPressed:
                if (event.key.code == sf::Keyboard::Escape)
                    window.close();
                break;

            case sf::Event::MouseMoved:
                mouseCallback(window, event.mouseMove.x, event.mouseMove.y);
                break;

            case sf::Event::LostFocus:
                // When window loses focus, show cursor
                window.setMouseCursorVisible(true);
                break;

            case sf::Event::GainedFocus:
                // When window gains focus, hide cursor and center it
                window.setMouseCursorVisible(false);
                sf::Mouse::setPosition(sf::Vector2i(WIDTH / 2, HEIGHT / 2), window);
                firstMouse = true;
                break;
            }
        }

        processKeyboard(window);
        Update();
        Render();

        window.display();
    }

    // Cleanup
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shaderProgram);

    return 0;
}