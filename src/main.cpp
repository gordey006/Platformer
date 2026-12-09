#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>

#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

const unsigned int WIDTH = 1000;
const unsigned int HEIGHT = 700;

int framebufferWidth = WIDTH;
int framebufferHeight = HEIGHT;

void framebufferSizeCallback(GLFWwindow* window, int width, int height)
{
    framebufferWidth = width;
    framebufferHeight = height;
    glViewport(0, 0, width, height);
}

const unsigned int SHADOW_WIDTH = 2048;
const unsigned int SHADOW_HEIGHT = 2048;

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

struct Particle
{
    glm::vec3 position;
    glm::vec3 velocity;
    float life;
    glm::vec3 color;
};

std::vector<Particle> particles;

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

// Чтение файлов шейдеров
std::string readFile(const char* path)
{
    std::ifstream file(path);

    if (!file.is_open())
    {
        std::cout << "Cannot open shader: " << path << std::endl;
        return "";
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    return buffer.str();
}

// Создание основной программы шейдеров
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

// Создание программы для карты теней
GLuint createDepthShaderProgram()
{
    std::string vertexCode = readFile("shaders/shadow_vertex.glsl");
    std::string fragmentCode = readFile("shaders/shadow_fragment.glsl");

    const char* vertexSource = vertexCode.c_str();
    const char* fragmentSource = fragmentCode.c_str();

    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexSource, NULL);
    glCompileShader(vertexShader);

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentSource, NULL);
    glCompileShader(fragmentShader);

    GLuint program = glCreateProgram();

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return program;
}

// Создание геометрии куба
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

    glVertexAttribPointer(
        0, 3, GL_FLOAT, GL_FALSE,
        6 * sizeof(float), (void*)0
    );
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1, 3, GL_FLOAT, GL_FALSE,
        6 * sizeof(float), (void*)(3 * sizeof(float))
    );
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

// Отрисовка куба
void drawCube(
    GLuint shaderProgram,
    GLuint VAO,
    glm::vec3 position,
    glm::vec3 size,
    glm::vec3 color,
    float rotation = 0.0f
)
{
    glm::mat4 model(1.0f);

    model = glm::translate(model, position);
    model = glm::rotate(model, rotation, glm::vec3(1.0f, 0.0f, 0.0f));
    model = glm::scale(model, size);

    glUniformMatrix4fv(
        glGetUniformLocation(shaderProgram, "model"),
        1,
        GL_FALSE,
        glm::value_ptr(model)
    );

    glUniform3fv(
        glGetUniformLocation(shaderProgram, "objectColor"),
        1,
        glm::value_ptr(color)
    );

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
}

// Проверка пересечения по горизонтали
bool horizontalCollision(
    glm::vec3 a,
    glm::vec3 b,
    glm::vec3 sizeA,
    glm::vec3 sizeB
)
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

// Создание частиц при прыжке
void createParticles()
{
    for (int i = 0; i < 12; i++)
    {
        Particle p;

        p.position = playerPosition - glm::vec3(0.0f, 0.3f, 0.0f);

        p.velocity = glm::vec3(
            (i % 3 - 1) * 2.0f,
            1.5f + (i % 4) * 0.5f,
            (i % 4 - 2) * 1.0f
        );

        p.life = 0.7f;
        p.color = glm::vec3(0.1f, 0.7f, 1.0f);

        particles.push_back(p);
    }
}

// Частицы при приземлении
void createLandingParticles(const glm::vec3& platformColor)
{
    for (int i = 0; i < 16; i++)
    {
        Particle p;

        p.position = playerPosition - glm::vec3(0.0f, PLAYER_SIZE / 2.0f, 0.0f);

        float angle = (6.2831853f * i) / 16.0f;
        float speed = 1.2f + (i % 4) * 0.25f;

        p.velocity = glm::vec3(
            std::cos(angle) * speed,
            0.8f + (i % 3) * 0.25f,
            std::sin(angle) * speed
        );

        p.life = 0.55f;
        p.color = platformColor;

        particles.push_back(p);
    }
}

// Обновление частиц
void updateParticles(float deltaTime)
{
    for (Particle& particle : particles)
    {
        particle.position += particle.velocity * deltaTime;
        particle.velocity.y -= 5.0f * deltaTime;
        particle.life -= deltaTime;
    }

    particles.erase(
        std::remove_if(
            particles.begin(),
            particles.end(),
            [](const Particle& p)
            {
                return p.life <= 0.0f;
            }
        ),
        particles.end()
    );
}

// Перезапуск игры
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

    particles.clear();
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
        WIDTH,
        HEIGHT,
        "Platformer",
        NULL,
        NULL
    );

    if (!window)
    {
        std::cout << "Window creation failed\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
    glViewport(0, 0, framebufferWidth, framebufferHeight);

    glewExperimental = GL_TRUE;

    if (glewInit() != GLEW_OK)
    {
        std::cout << "GLEW initialization failed\n";
        glfwTerminate();
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    // Создаём основную программу шейдеров
    GLuint shaderProgram = createShaderProgram();

    // Создаём программу теней
    GLuint depthShaderProgram = createDepthShaderProgram();

    // Создаём геометрию куба
    GLuint VAO, VBO;
    createCube(VAO, VBO);

    // Создаём буфер карты теней
    GLuint depthMapFBO;
    GLuint depthMap;

    glGenFramebuffers(1, &depthMapFBO);
    glGenTextures(1, &depthMap);

    glBindTexture(GL_TEXTURE_2D, depthMap);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_DEPTH_COMPONENT,
        SHADOW_WIDTH,
        SHADOW_HEIGHT,
        0,
        GL_DEPTH_COMPONENT,
        GL_FLOAT,
        NULL
    );

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

    float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };

    glTexParameterfv(
        GL_TEXTURE_2D,
        GL_TEXTURE_BORDER_COLOR,
        borderColor
    );

    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);

    glFramebufferTexture2D(
        GL_FRAMEBUFFER,
        GL_DEPTH_ATTACHMENT,
        GL_TEXTURE_2D,
        depthMap,
        0
    );

    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        std::cout << "Shadow framebuffer is not complete\n";
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    float lastFrame = 0.0f;

    while (!glfwWindowShouldClose(window))
    {
        float currentFrame = glfwGetTime();
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        if (deltaTime > 0.05f)
            deltaTime = 0.05f;

        glfwPollEvents();

        // Не рисуем кадр, если окно свёрнуто и его размер равен нулю.
        if (framebufferWidth == 0 || framebufferHeight == 0)
            continue;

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

            // Проверяем, не сошёл ли куб с края платформы
            if (grounded && !hasGroundSupport())
            {
                grounded = false;
            }

            // Прыжок
            if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && grounded)
            {
                verticalSpeed = JUMP_POWER;
                grounded = false;

                targetRotation = jumpRotation - glm::radians(90.0f);
                isRotating = true;

                createParticles();
            }

            // Гравитация
            if (!grounded)
            {
                verticalSpeed -= GRAVITY * deltaTime;
                playerPosition.y += verticalSpeed * deltaTime;
            }

            // Поворот куба на 90 градусов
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

            // Проверка приземления
            if (!grounded && verticalSpeed <= 0.0f)
            {
                float currentBottom = playerPosition.y - PLAYER_SIZE / 2.0f;

                for (const Platform& platform : platforms)
                {
                    float platformTop =
                        platform.position.y + platform.size.y / 2.0f;

                    bool crossedPlatform =
                        previousBottom >= platformTop - 0.02f &&
                        currentBottom <= platformTop;

                    if (crossedPlatform && isAbovePlatform(platform))
                    {
                        playerPosition.y = platformTop + PLAYER_SIZE / 2.0f;
                        verticalSpeed = 0.0f;
                        grounded = true;
                        createLandingParticles(platform.color);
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

            // Проверка падения
            if (playerPosition.y < -5.0f)
            {
                gameOver = true;
            }
        }

        // Обновление частиц
        updateParticles(deltaTime);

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

        float aspectRatio = 1.0f;
        if (framebufferHeight > 0)
            aspectRatio = (float)framebufferWidth / (float)framebufferHeight;

        glm::mat4 projection = glm::perspective(
            glm::radians(45.0f),
            aspectRatio,
            0.1f,
            100.0f
        );

        // Положение источника света
        glm::vec3 lightPos(3.0f, 8.0f, 3.0f);

        // Матрицы для источника света
        glm::mat4 lightProjection = glm::ortho(
            -25.0f, 25.0f,
            -25.0f, 25.0f,
            1.0f, 50.0f
        );

        glm::mat4 lightView = glm::lookAt(
            lightPos,
            glm::vec3(0.0f, 0.0f, -9.0f),
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        glm::mat4 lightSpaceMatrix = lightProjection * lightView;

        // создание карты теней
        glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);

        glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);
        glClear(GL_DEPTH_BUFFER_BIT);

        // Небольшое смещение глубины уменьшает self-shadowing
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(2.0f, 4.0f);

        glUseProgram(depthShaderProgram);

        glUniformMatrix4fv(
            glGetUniformLocation(depthShaderProgram, "lightSpaceMatrix"),
            1,
            GL_FALSE,
            glm::value_ptr(lightSpaceMatrix)
        );

        // Поверхность под платформами (участвует в построении карты теней).
        drawCube(
            depthShaderProgram,
            VAO,
            glm::vec3(0.0f, -3.0f, -9.0f),
            glm::vec3(60.0f, 0.2f, 60.0f),
            glm::vec3(0.12f, 0.42f, 0.16f)
        );

        // Платформы
        for (const Platform& platform : platforms)
        {
            drawCube(
                depthShaderProgram,
                VAO,
                platform.position,
                platform.size,
                platform.color
            );
        }

        // Ловушки
        for (const Hazard& hazard : hazards)
        {
            drawCube(
                depthShaderProgram,
                VAO,
                hazard.position,
                hazard.size,
                glm::vec3(0.9f, 0.1f, 0.1f)
            );
        }

        // Игрок
        drawCube(
            depthShaderProgram,
            VAO,
            playerPosition,
            glm::vec3(PLAYER_SIZE),
            glm::vec3(0.2f, 0.7f, 1.0f),
            jumpRotation
        );

        // Возвращаем обычный экран и отключаем смещение глубины.
        glDisable(GL_POLYGON_OFFSET_FILL);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, framebufferWidth, framebufferHeight);

        // обычная отрисовка
        glClearColor(0.95f, 0.43f, 0.20f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        glUniformMatrix4fv(
            glGetUniformLocation(shaderProgram, "view"),
            1,
            GL_FALSE,
            glm::value_ptr(view)
        );

        glUniformMatrix4fv(
            glGetUniformLocation(shaderProgram, "projection"),
            1,
            GL_FALSE,
            glm::value_ptr(projection)
        );

        glUniformMatrix4fv(
            glGetUniformLocation(shaderProgram, "lightSpaceMatrix"),
            1,
            GL_FALSE,
            glm::value_ptr(lightSpaceMatrix)
        );

        glUniform3fv(
            glGetUniformLocation(shaderProgram, "lightPos"),
            1,
            glm::value_ptr(lightPos)
        );

        glUniform3fv(
            glGetUniformLocation(shaderProgram, "viewPos"),
            1,
            glm::value_ptr(cameraPosition)
        );

        // Подключаем карту теней
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, depthMap);

        glUniform1i(
            glGetUniformLocation(shaderProgram, "shadowMap"),
            0
        );

        // Поверхность под платформами.
        drawCube(
            shaderProgram,
            VAO,
            glm::vec3(0.0f, -3.0f, -9.0f),
            glm::vec3(60.0f, 0.2f, 60.0f),
            glm::vec3(0.12f, 0.42f, 0.16f)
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

        // Отрисовка частиц
        for (const Particle& particle : particles)
        {
            float brightness = particle.life / 0.7f;

            drawCube(
                shaderProgram,
                VAO,
                particle.position,
                glm::vec3(0.08f),
                particle.color * brightness
            );
        }

        // Название окна
        if (gameOver)
            glfwSetWindowTitle(window, "GAME OVER - Press R to restart");
        else if (gameWon)
            glfwSetWindowTitle(window, "YOU WIN! - Press R to restart");
        else
            glfwSetWindowTitle(window, "Platformer");

        glfwSwapBuffers(window);
    }

    // Очистка ресурсов
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);

    glDeleteFramebuffers(1, &depthMapFBO);
    glDeleteTextures(1, &depthMap);

    glDeleteProgram(shaderProgram);
    glDeleteProgram(depthShaderProgram);

    glfwTerminate();

    return 0;
}
