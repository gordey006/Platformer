#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

const unsigned int WIDTH = 1000;
const unsigned int HEIGHT = 700;

const float GRAVITY = 18.0f;
const float JUMP_POWER = 8.5f;
const float PLAYER_SPEED = 5.0f;
const float PLAYER_SIZE = 0.8f;

float jumpRotation = 0.0f;
float targetRotation = 0.0f;
float rotationSpeed = 5.0f;
bool isRotating = false;

float verticalSpeed = 0.0f;

bool grounded = true;
bool gameOver = false;
bool gameWon = false;

glm::vec3 playerPosition(0.0f, 0.4f, 0.0f);

struct Platform
{
    glm::vec3 position;
    glm::vec3 size;
    glm::vec3 color;
};

struct Hazard
{
    glm::vec3 position;
    glm::vec3 size;
};

std::vector<Platform> platforms =
{
    {{0.0f, -0.5f, 0.0f},     {4.0f, 1.0f, 4.0f}, {0.2f, 0.6f, 0.9f}},
    {{0.0f, 0.5f, -5.5f},     {3.0f, 1.0f, 3.0f}, {0.2f, 0.8f, 0.4f}},
    {{2.0f, 1.0f, -10.0f},    {3.0f, 1.0f, 3.0f}, {0.8f, 0.6f, 0.2f}},
    {{-1.0f, 1.5f, -14.5f},   {3.0f, 1.0f, 3.0f}, {0.7f, 0.3f, 0.8f}},
    {{-1.0f, 1.5f, -19.0f},   {4.0f, 1.0f, 4.0f}, {0.2f, 0.7f, 0.8f}}
};

std::vector<Hazard> hazards =
{
    {{0.0f, 1.2f, -5.5f}, {0.8f, 0.8f, 0.8f}},
    {{2.0f, 1.7f, -10.0f}, {0.8f, 0.8f, 0.8f}}
};

std::string readFile(const char* path)
{
    std::ifstream file(path);
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

GLuint createShaderProgram()
{
    std::string vertexCode = readFile("shaders/vertex.glsl");
    std::string fragmentCode = readFile("shaders/fragment.glsl");

    const char* vertexSource = vertexCode.c_str();
    const char* fragmentSource = fragmentCode.c_str();

    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexSource, NULL);
    glCompileShader(vertexShader);

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentSource, NULL);
    glCompileShader(fragmentShader);

    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return shaderProgram;
}

void createCube(GLuint& VAO, GLuint& VBO)
{
    float vertices[] =
    {
        -0.5f,-0.5f,-0.5f,  0,0,-1,
         0.5f, 0.5f,-0.5f,  0,0,-1,
         0.5f,-0.5f,-0.5f,  0,0,-1,
         0.5f, 0.5f,-0.5f,  0,0,-1,
        -0.5f,-0.5f,-0.5f,  0,0,-1,
        -0.5f, 0.5f,-0.5f,  0,0,-1,

        -0.5f,-0.5f, 0.5f,  0,0,1,
         0.5f,-0.5f, 0.5f,  0,0,1,
         0.5f, 0.5f, 0.5f,  0,0,1,
         0.5f, 0.5f, 0.5f,  0,0,1,
        -0.5f, 0.5f, 0.5f,  0,0,1,
        -0.5f,-0.5f, 0.5f,  0,0,1,

        -0.5f, 0.5f, 0.5f, -1,0,0,
        -0.5f, 0.5f,-0.5f, -1,0,0,
        -0.5f,-0.5f,-0.5f, -1,0,0,
        -0.5f,-0.5f,-0.5f, -1,0,0,
        -0.5f,-0.5f, 0.5f, -1,0,0,
        -0.5f, 0.5f, 0.5f, -1,0,0,

         0.5f, 0.5f, 0.5f,  1,0,0,
         0.5f,-0.5f,-0.5f,  1,0,0,
         0.5f, 0.5f,-0.5f,  1,0,0,
         0.5f,-0.5f,-0.5f,  1,0,0,
         0.5f, 0.5f, 0.5f,  1,0,0,
         0.5f,-0.5f, 0.5f,  1,0,0,

        -0.5f,-0.5f,-0.5f,  0,-1,0,
         0.5f,-0.5f,-0.5f,  0,-1,0,
         0.5f,-0.5f, 0.5f,  0,-1,0,
         0.5f,-0.5f, 0.5f,  0,-1,0,
        -0.5f,-0.5f, 0.5f,  0,-1,0,
        -0.5f,-0.5f,-0.5f,  0,-1,0,

        -0.5f, 0.5f,-0.5f,  0,1,0,
         0.5f, 0.5f, 0.5f,  0,1,0,
         0.5f, 0.5f,-0.5f,  0,1,0,
         0.5f, 0.5f, 0.5f,  0,1,0,
        -0.5f, 0.5f,-0.5f,  0,1,0,
        -0.5f, 0.5f, 0.5f,  0,1,0
    };

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                          6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                          6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
}

void drawCube(GLuint shaderProgram, GLuint VAO,
              glm::vec3 position, glm::vec3 size,
              glm::vec3 color, float rotation = 0.0f)
{
    glm::mat4 model(1.0f);

    model = glm::translate(model, position);
    model = glm::rotate(model, rotation, glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::scale(model, size);

    glUniformMatrix4fv(
        glGetUniformLocation(shaderProgram, "model"),
        1, GL_FALSE, glm::value_ptr(model)
    );

    glUniform3fv(
        glGetUniformLocation(shaderProgram, "objectColor"),
        1, glm::value_ptr(color)
    );

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

bool horizontalCollision(glm::vec3 a, glm::vec3 b,
                         glm::vec3 sizeA, glm::vec3 sizeB)
{
    return
        std::abs(a.x - b.x) < (sizeA.x + sizeB.x) / 2.0f &&
        std::abs(a.z - b.z) < (sizeA.z + sizeB.z) / 2.0f;
}

// Проверяем, находится ли куб над платформой
bool isAbovePlatform(const Platform& platform)
{
    return horizontalCollision(
        playerPosition,
        platform.position,
        glm::vec3(PLAYER_SIZE),
        platform.size
    );
}

// Проверяем, есть ли под кубом платформа
bool hasGroundSupport()
{
    float playerBottom = playerPosition.y - PLAYER_SIZE / 2.0f;

    for (const Platform& platform : platforms)
    {
        float platformTop = platform.position.y + platform.size.y / 2.0f;

        if (isAbovePlatform(platform) &&
            std::abs(playerBottom - platformTop) < 0.05f)
        {
            return true;
        }
    }

    return false;
}

void resetGame()
{
    playerPosition = glm::vec3(0.0f, 0.4f, 0.0f);

    verticalSpeed = 0.0f;

    jumpRotation = 0.0f;
    targetRotation = 0.0f;
    isRotating = false;

    grounded = true;
    gameOver = false;
    gameWon = false;
}

int main()
{
    if (!glfwInit())
    {
        std::cout << "GLFW initialization failed\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(
        WIDTH, HEIGHT, "CubeJumper3D", NULL, NULL
    );

    if (!window)
    {
        std::cout << "Window creation failed\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    glewExperimental = GL_TRUE;

    if (glewInit() != GLEW_OK)
    {
        std::cout << "GLEW initialization failed\n";
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    GLuint shaderProgram = createShaderProgram();

    GLuint VAO, VBO;
    createCube(VAO, VBO);

    float lastFrame = 0.0f;

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = glfwGetTime();
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        if (deltaTime > 0.05f)
            deltaTime = 0.05f;

        glfwPollEvents();

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        if (gameOver || gameWon)
        {
            if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
                resetGame();
        }
        else
        {
            // Сохраняем предыдущую высоту куба
            float previousBottom = playerPosition.y - PLAYER_SIZE / 2.0f;

            // Управление по горизонтали
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
                playerPosition.x -= PLAYER_SPEED * deltaTime;

            if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
                playerPosition.x += PLAYER_SPEED * deltaTime;

            if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
                playerPosition.z -= PLAYER_SPEED * deltaTime;

            if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
                playerPosition.z += PLAYER_SPEED * deltaTime;

            // Если куб стоял на платформе, проверяем, не сошёл ли он с края
            if (grounded && !hasGroundSupport())
            {
                grounded = false;
            }

            // Прыжок возможен только с платформы
            if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && grounded)
            {
                verticalSpeed = JUMP_POWER;
                grounded = false;

                targetRotation = jumpRotation - glm::radians(90.0f);
                isRotating = true;
            }

            // Гравитация действует, когда куб находится в воздухе
            if (!grounded)
            {
                verticalSpeed -= GRAVITY * deltaTime;
                playerPosition.y += verticalSpeed * deltaTime;
            }

            // Поворот куба ровно на 90 градусов
            if (isRotating)
            {
                float difference = targetRotation - jumpRotation;
                float step = rotationSpeed * deltaTime;

                if (std::abs(difference) <= step)
                {
                    jumpRotation = targetRotation;
                    isRotating = false;
                }
                else
                {
                    if (difference > 0)
                        jumpRotation += step;
                    else
                        jumpRotation -= step;
                }
            }

            // Проверка приземления на платформы
            if (!grounded && verticalSpeed <= 0.0f)
            {
                float currentBottom = playerPosition.y - PLAYER_SIZE / 2.0f;

                for (const Platform& platform : platforms)
                {
                    float platformTop =
                        platform.position.y + platform.size.y / 2.0f;

                    // Проверяем, пересёк ли куб верх платформы сверху вниз
                    bool crossedPlatform =
                        previousBottom >= platformTop - 0.02f &&
                        currentBottom <= platformTop;

                    if (crossedPlatform && isAbovePlatform(platform))
                    {
                        playerPosition.y = platformTop + PLAYER_SIZE / 2.0f;
                        verticalSpeed = 0.0f;
                        grounded = true;
                        break;
                    }
                }
            }

            // Проверка финишной платформы
            if (grounded)
            {
                const Platform& finishPlatform = platforms.back();

                if (isAbovePlatform(finishPlatform))
                {
                    float playerBottom = playerPosition.y - PLAYER_SIZE / 2.0f;
                    float finishTop =
                        finishPlatform.position.y + finishPlatform.size.y / 2.0f;

                    if (std::abs(playerBottom - finishTop) < 0.05f)
                    {
                        gameWon = true;
                    }
                }
            }

            // Проверка столкновения с ловушками
            for (const Hazard& hazard : hazards)
            {
                if (horizontalCollision(
                    playerPosition,
                    hazard.position,
                    glm::vec3(PLAYER_SIZE),
                    hazard.size))
                {
                    if (std::abs(playerPosition.y - hazard.position.y) < 0.9f)
                    {
                        gameOver = true;
                    }
                }
            }

            // Проверка падения за пределы уровня
            if (playerPosition.y < -5.0f)
            {
                gameOver = true;
            }
        }

        // Камера
        glm::vec3 cameraPosition(
            playerPosition.x,
            playerPosition.y + 5.0f,
            playerPosition.z + 8.0f
        );

        glm::mat4 view = glm::lookAt(
            cameraPosition,
            playerPosition + glm::vec3(0.0f, 0.0f, -3.0f),
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        glm::mat4 projection = glm::perspective(
            glm::radians(45.0f),
            (float)WIDTH / (float)HEIGHT,
            0.1f,
            100.0f
        );

        glClearColor(0.08f, 0.09f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        glUniformMatrix4fv(
            glGetUniformLocation(shaderProgram, "view"),
            1, GL_FALSE, glm::value_ptr(view)
        );

        glUniformMatrix4fv(
            glGetUniformLocation(shaderProgram, "projection"),
            1, GL_FALSE, glm::value_ptr(projection)
        );

        glUniform3f(
            glGetUniformLocation(shaderProgram, "lightPos"),
            3.0f, 8.0f, 3.0f
        );

        glUniform3fv(
            glGetUniformLocation(shaderProgram, "viewPos"),
            1, glm::value_ptr(cameraPosition)
        );

        // Отрисовка платформ
        for (const Platform& platform : platforms)
        {
            drawCube(
                shaderProgram,
                VAO,
                platform.position,
                platform.size,
                platform.color
            );
        }

        // Отрисовка ловушек
        for (const Hazard& hazard : hazards)
        {
            drawCube(
                shaderProgram,
                VAO,
                hazard.position,
                hazard.size,
                glm::vec3(0.9f, 0.1f, 0.1f)
            );
        }

        // Отрисовка игрока
        drawCube(
            shaderProgram,
            VAO,
            playerPosition,
            glm::vec3(PLAYER_SIZE),
            glm::vec3(0.2f, 0.7f, 1.0f),
            jumpRotation
        );

        if (gameOver)
            glfwSetWindowTitle(window, "GAME OVER - Press R to restart");
        else if (gameWon)
            glfwSetWindowTitle(window, "YOU WIN! - Press R to restart");
        else
            glfwSetWindowTitle(window, "CubeJumper3D");

        glfwSwapBuffers(window);
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shaderProgram);

    glfwTerminate();

    return 0;
}
