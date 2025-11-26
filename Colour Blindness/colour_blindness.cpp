#include <iostream>
#include <string>

// --- Mandatory Headers ---

// 1. GLAD - OPEN OPENGL function pointers
#include <glad/glad.h> 

// 2. GLFW
#include <GLFW/glfw3.h> // Includes OpenGL headers automatically - creating windows

// 3. STB_IMAGE - provides image manipulation functionality
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h" 

// --- Global Matrices for Color Blindness Simulation ---
const float PROTANOPIA_MATRIX[9] = {
    0.56667f, 0.43333f, 0.00000f,
    0.55833f, 0.44167f, 0.00000f,
    0.00000f, 0.24167f, 0.75833f
};

const float DEUTERANOPIA_MATRIX[9] = {
    0.62500f, 0.37500f, 0.00000f,
    0.70000f, 0.30000f, 0.00000f,
    0.00000f, 0.30000f, 0.70000f
};

const float TRITANOPIA_MATRIX[9] = {
    0.95000f, 0.05000f, 0.00000f,
    0.00000f, 0.43333f, 0.56667f,
    0.00000f, 0.47500f, 0.52500f
};

const float NORMAL_MATRIX[9] = {
    1.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 1.0f
};

// --- GLSL Shader Sources --- [controls shaders graphics rendering]
const char* vertexShaderSource = R"glsl(
#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aTexCoord;

out vec2 TexCoords;

void main()
{
    gl_Position = vec4(aPos, 1.0);
    TexCoords = aTexCoord;
}
)glsl";

const char* fragmentShaderSource = R"glsl(
#version 330 core
in vec2 TexCoords;
uniform sampler2D image;
uniform mat3 colorDeficiencyMatrix; 

out vec4 FragColor;

void main()
{
    vec4 texColor = texture(image, TexCoords);
    vec3 originalRGB = texColor.rgb;

    // Apply the Color Deficiency Transform
    vec3 simulatedRGB = colorDeficiencyMatrix * originalRGB;

    FragColor = vec4(simulatedRGB, texColor.a);
}
)glsl";


// --- Helper Function: Compiling and Linking Shaders (Made static) ---
static unsigned int compile_shaders(const char* vShaderCode, const char* fShaderCode)
{
    unsigned int vertex, fragment;
    int success;
    char infoLog[512];

    // 1. Compile Vertex Shader
    vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vShaderCode, NULL);
    glCompileShader(vertex);
    glGetShaderiv(vertex, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(vertex, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n" << infoLog << std::endl;
        return 0;
    }

    // 2. Compile Fragment Shader
    fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fShaderCode, NULL);
    glCompileShader(fragment);
    glGetShaderiv(fragment, GL_COMPILE_STATUS, &success);
    if (!success) {
        glGetShaderInfoLog(fragment, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n" << infoLog << std::endl;
        return 0;
    }

    // 3. Link Program
    unsigned int ID = glCreateProgram();
    glAttachShader(ID, vertex);
    glAttachShader(ID, fragment);
    glLinkProgram(ID);
    glGetProgramiv(ID, GL_LINK_STATUS, &success);
    if (!success) {
        glGetProgramInfoLog(ID, 512, NULL, infoLog);
        std::cerr << "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" << infoLog << std::endl;
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        return 0;
    }

    // 4. Cleanup
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    return ID;
}

// --- Helper Function: Loading Texture from File (Made static) ---
static unsigned int load_texture(const char* filepath)
{
    unsigned int textureID = 0; // Initialize to 0 in case of failure
    glGenTextures(1, &textureID);

    if (textureID == 0) return 0;

    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    int width, height, nrChannels;
    stbi_set_flip_vertically_on_load(true);

    unsigned char* data = stbi_load(filepath, &width, &height, &nrChannels, 0);

    if (data)
    {
        GLenum format = GL_RGB;
        if (nrChannels == 4) format = GL_RGBA;

        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        std::cout << "Texture loaded successfully from " << filepath << std::endl;
    }
    else
    {
        std::cerr << "ERROR::TEXTURE::FAILED_TO_LOAD_IMAGE: " << filepath << " (Using fallback background.)" << std::endl;
        glDeleteTextures(1, &textureID);
        textureID = 0;
    }
    stbi_image_free(data);
    return textureID;
}

// --- Main Program ---
int main()
{
    if (!glfwInit())
        return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    int windowWidth = 800;
    int windowHeight = 600;
    GLFWwindow* window = glfwCreateWindow(windowWidth, windowHeight, "Color Blindness Simulator", NULL, NULL);
    if (!window)
    {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        glfwTerminate();
        return -1;
    }

    glViewport(0, 0, windowWidth, windowHeight);

    unsigned int shaderProgram = compile_shaders(vertexShaderSource, fragmentShaderSource);
    if (shaderProgram == 0) {
        std::cerr << "Application failed to start due to shader error." << std::endl;
        glfwTerminate();
        return -1;
    }
    glUseProgram(shaderProgram);

    // Get the uniform locations (only if shaderProgram is valid)
    int matrixLoc = glGetUniformLocation(shaderProgram, "colorDeficiencyMatrix");
    int imageLoc = glGetUniformLocation(shaderProgram, "image");
    glUniform1i(imageLoc, 0);

    // --- STEP 4: Setup Full-Screen Quad (2 Triangles) ---
    float quadVertices[] = {
        // positions        // texture coords
        -1.0f,  1.0f, 0.0f, 0.0f, 1.0f, // top left
        -1.0f, -1.0f, 0.0f, 0.0f, 0.0f, // bottom left
         1.0f, -1.0f, 0.0f, 1.0f, 0.0f, // bottom right

        -1.0f,  1.0f, 0.0f, 0.0f, 1.0f, // top left
         1.0f, -1.0f, 0.0f, 1.0f, 0.0f, // bottom right
         1.0f,  1.0f, 0.0f, 1.0f, 1.0f  // top right
    };
    unsigned int quadVAO, quadVBO;
    glGenVertexArrays(1, &quadVAO);
    glGenBuffers(1, &quadVBO);

    // Bind VAO and VBO to setup attributes - 
    glBindVertexArray(quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), &quadVertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // --- STEP 5: Load Texture ---
    // FIX: Using the absolute path provided by the user and fixing the slash format.
    const char* imagePath = "./image.jpg";
    unsigned int textureID = load_texture(imagePath);

    // Set fallback color if texture failed to load
    if (textureID == 0) {
        glClearColor(0.1f, 0.1f, 0.2f, 1.0f);
    }
    else {
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    }

    // --- STEP 6: Main Render Loop ---
    const float* currentMatrix = PROTANOPIA_MATRIX;

    std::cout << "\nControls:\n";
    std::cout << "  Key 1: Normal Vision\n";
    std::cout << "  Key 2: Protanopia (Red-Blind)\n";
    std::cout << "  Key 3: Deuteranopia (Green-Blind)\n";
    std::cout << "  Key 4: Tritanopia (Blue-Blind)\n";

    while (!glfwWindowShouldClose(window))
    {
        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) currentMatrix = NORMAL_MATRIX;
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) currentMatrix = PROTANOPIA_MATRIX;
        if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) currentMatrix = DEUTERANOPIA_MATRIX;
        if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS) currentMatrix = TRITANOPIA_MATRIX;

        glClear(GL_COLOR_BUFFER_BIT);

        // Render the image only if it loaded successfully (textureID != 0)
        if (textureID != 0 && shaderProgram != 0)
        {
            glUseProgram(shaderProgram);

            if (matrixLoc != -1) {
                glUniformMatrix3fv(matrixLoc, 1, GL_FALSE, currentMatrix);
            }

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, textureID);

            glBindVertexArray(quadVAO);
            glDrawArrays(GL_TRIANGLES, 0, 6);
            glBindVertexArray(0);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // --- STEP 7: Cleanup ---
    if (textureID != 0) glDeleteTextures(1, &textureID);
    glDeleteVertexArrays(1, &quadVAO);
    glDeleteBuffers(1, &quadVBO);
    glDeleteProgram(shaderProgram);

    glfwTerminate();
    return 0;
}