
#include <SDL2/SDL.h>
#include <SDL2/SDL_opengles2.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <string>

using namespace std;

// Window dimensions
const int WIDTH = 800;
const int HEIGHT = 600;

// Cube vertex data
vector<GLfloat> vertices;

// Rotation variables
float angleX = 0.0f;
float angleY = 0.0f;
float angleZ = 0.0f;

bool running = true;
bool rotating = true;

// Add one cube face using two triangles
void addFace(
    float p0[3],
    float p1[3],
    float p2[3],
    float p3[3],
    float r, float g, float b)
{
    float points[] = {
        p0[0],p0[1],p0[2],
        p1[0],p1[1],p1[2],
        p2[0],p2[1],p2[2],

        p0[0],p0[1],p0[2],
        p2[0],p2[1],p2[2],
        p3[0],p3[1],p3[2]
    };

    for (int i = 0; i < 6; i++)
    {
        vertices.push_back(points[i*3]);
        vertices.push_back(points[i*3+1]);
        vertices.push_back(points[i*3+2]);

        vertices.push_back(r);
        vertices.push_back(g);
        vertices.push_back(b);
    }
}

// Create six cube faces
void createCube()
{
    vertices.clear();

    float a[3] = {-1,-1, 1};
    float b[3] = { 1,-1, 1};
    float c[3] = { 1, 1, 1};
    float d[3] = {-1, 1, 1};

    float e[3] = {-1,-1,-1};
    float f[3] = { 1,-1,-1};
    float g[3] = { 1, 1,-1};
    float h[3] = {-1, 1,-1};

    // Front - Red
    addFace(a,b,c,d, 1,0,0);

    // Back - Green
    addFace(f,e,h,g, 0,1,0);

    // Right - Blue
    addFace(b,f,g,c, 0,0,1);

    // Left - Yellow
    addFace(e,a,d,h, 1,1,0);

    // Top - Purple
    addFace(d,c,g,h, 1,0,1);

    // Bottom - Cyan
    addFace(e,f,b,a, 0,1,1);
}

// Matrix multiplication
void multiply(
    const float A[16],
    const float B[16],
    float result[16])
{
    for (int row = 0; row < 4; row++)
    {
        for (int col = 0; col < 4; col++)
        {
            result[col*4+row] = 0;

            for (int k = 0; k < 4; k++)
            {
                result[col*4+row] +=
                    A[k*4+row] * B[col*4+k];
            }
        }
    }
}

// Create identity matrix
void setIdentity(float m[16])
{
    for (int i = 0; i < 16; i++)
        m[i] = 0;

    m[0] = 1;
    m[5] = 1;
    m[10] = 1;
    m[15] = 1;
}
// Create perspective projection
void perspective(
    float m[16],
    float fov,
    float aspect,
    float nearPlane,
    float farPlane)
{
    for (int i = 0; i < 16; i++)
        m[i] = 0;

    float f = 1.0f / tanf(fov * 0.5f);

    m[0] = f / aspect;
    m[5] = f;

    m[10] = (farPlane + nearPlane) /
            (nearPlane - farPlane);

    m[11] = -1;

    m[14] = (2 * farPlane * nearPlane) /
            (nearPlane - farPlane);
}

// Create rotation matrices
void makeRotationX(float m[16], float angle)
{
    setIdentity(m);

    float c = cosf(angle);
    float s = sinf(angle);

    m[5] = c;
    m[6] = s;
    m[9] = -s;
    m[10] = c;
}

void makeRotationY(float m[16], float angle)
{
    setIdentity(m);

    float c = cosf(angle);
    float s = sinf(angle);

    m[0] = c;
    m[2] = -s;
    m[8] = s;
    m[10] = c;
}

void makeRotationZ(float m[16], float angle)
{
    setIdentity(m);

    float c = cosf(angle);
    float s = sinf(angle);

    m[0] = c;
    m[1] = s;
    m[4] = -s;
    m[5] = c;
}

// Create translation matrix
void makeTranslation(float m[16])
{
    setIdentity(m);
    m[14] = -4.5f;
}

// Compile shader
GLuint compileShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);

    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);

    GLint success = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success)
    {
        char log[1024];

        glGetShaderInfoLog(shader, 1024, NULL, log);

        cout << "Shader compilation error: "
             << log << endl;

        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

// Create shader program
GLuint createShaderProgram()
{
    const char* vertexShaderSource =
        "attribute vec3 aPosition;\n"
        "attribute vec3 aColor;\n"
        "uniform mat4 uMVP;\n"
        "varying vec3 vColor;\n"
        "void main()\n"
        "{\n"
        "   gl_Position = uMVP * vec4(aPosition,1.0);\n"
        "   vColor = aColor;\n"
        "}\n";

    const char* fragmentShaderSource =
        "precision mediump float;\n"
        "varying vec3 vColor;\n"
        "void main()\n"
        "{\n"
        "   gl_FragColor = vec4(vColor,1.0);\n"
        "}\n";

    GLuint vertexShader =
        compileShader(GL_VERTEX_SHADER, vertexShaderSource);

    GLuint fragmentShader =
        compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);

    if (!vertexShader || !fragmentShader)
        return 0;

    GLuint program = glCreateProgram();

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);

    glBindAttribLocation(program, 0, "aPosition");
    glBindAttribLocation(program, 1, "aColor");

    glLinkProgram(program);

    GLint success = 0;

    glGetProgramiv(program, GL_LINK_STATUS, &success);

    if (!success)
    {
        char log[1024];

        glGetProgramInfoLog(program, 1024, NULL, log);

        cout << "Program linking error: "
             << log << endl;

        glDeleteProgram(program);
        program = 0;
    }

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    return program;
}

// Main function
int main()
{
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) != 0)
    {
        cout << "SDL Error: "
             << SDL_GetError() << endl;

        return 1;
    }

    // Request OpenGL ES context
    SDL_GL_SetAttribute(
        SDL_GL_CONTEXT_PROFILE_MASK,
        SDL_GL_CONTEXT_PROFILE_ES);

    SDL_GL_SetAttribute(
        SDL_GL_CONTEXT_MAJOR_VERSION, 2);

    SDL_GL_SetAttribute(
        SDL_GL_CONTEXT_MINOR_VERSION, 0);

    SDL_GL_SetAttribute(
        SDL_GL_DEPTH_SIZE, 24);

    SDL_GL_SetAttribute(
        SDL_GL_DOUBLEBUFFER, 1);

    // Create window
    SDL_Window* window = SDL_CreateWindow(
        "3D Graphics Engine",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        WIDTH,
        HEIGHT,
        SDL_WINDOW_OPENGL |
        SDL_WINDOW_SHOWN |
        SDL_WINDOW_RESIZABLE
    );

    if (!window)
    {
        cout << "Window Error: "
             << SDL_GetError() << endl;

        SDL_Quit();
        return 1;
    }

    // Create OpenGL context
    SDL_GLContext context = SDL_GL_CreateContext(window);

    if (!context)
    {
        cout << "OpenGL Error: "
             << SDL_GetError() << endl;

        SDL_DestroyWindow(window);
        SDL_Quit();

        return 1;
    }

    cout << "OpenGL Version: "
         << (const char*)glGetString(GL_VERSION)
         << endl;

    SDL_GL_SetSwapInterval(1);

    // Create cube
    createCube();

    // Create shaders
    GLuint shaderProgram = createShaderProgram();

    if (!shaderProgram)
    {
        cout << "Shader program creation failed." << endl;

        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();

        return 1;
    }

    // Create vertex buffer
    GLuint VBO;

    glGenBuffers(1, &VBO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(
        GL_ARRAY_BUFFER,
        vertices.size() * sizeof(GLfloat),
        vertices.data(),
        GL_STATIC_DRAW
    );

    // Enable depth testing
    glEnable(GL_DEPTH_TEST);

    glDepthFunc(GL_LEQUAL);

    // Find shader locations
    GLint mvpLocation =
        glGetUniformLocation(shaderProgram, "uMVP");

    // Matrix variables
    float projection[16];
    float rotationX[16];
    float rotationY[16];
    float rotationZ[16];
    float translation[16];

    float temp1[16];
    float temp2[16];
    float model[16];
    float mvp[16];

    Uint32 previousTime = SDL_GetTicks();

    // Main rendering loop
    while (running)
    {
        SDL_Event event;

        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_QUIT)
            {
                running = false;
            }

            // Keyboard controls
            if (event.type == SDL_KEYDOWN)
            {
                if (event.key.keysym.sym == SDLK_ESCAPE)
                    running = false;

                if (event.key.keysym.sym == SDLK_SPACE)
                    rotating = !rotating;

                if (event.key.keysym.sym == SDLK_r)
                {
                    angleX = 0;
                    angleY = 0;
                    angleZ = 0;
                }
            }

            // Touch screen: pause or resume
            if (event.type == SDL_FINGERDOWN)
            {
                rotating = !rotating;
            }

            // Mouse: pause or resume
            if (event.type == SDL_MOUSEBUTTONDOWN)
            {
                rotating = !rotating;
            }
        }

        // Calculate elapsed time
        Uint32 currentTime = SDL_GetTicks();

        float deltaTime =
            (currentTime - previousTime) / 1000.0f;

        previousTime = currentTime;

        // Update rotation
        if (rotating)
        {
            angleX += 0.8f * deltaTime;
            angleY += 1.0f * deltaTime;
            angleZ += 0.5f * deltaTime;
        }

        // Get actual window size
        int width, height;

        SDL_GL_GetDrawableSize(window, &width, &height);

        if (height == 0)
            height = 1;

        glViewport(0, 0, width, height);

        // Clear screen
        glClearColor(0.05f, 0.05f, 0.12f, 1.0f);

        glClear(
            GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT
        );

        // Create perspective matrix
        perspective(
            projection,
            1.0472f,
            (float)width / height,
            0.1f,
            100.0f
        );

        // Create rotation matrices
        makeRotationX(rotationX, angleX);
        makeRotationY(rotationY, angleY);
        makeRotationZ(rotationZ, angleZ);

        makeTranslation(translation);

        // Combine transformations
        multiply(rotationY, rotationX, temp1);
        multiply(rotationZ, temp1, temp2);
        multiply(translation, temp2, model);

        // Calculate final MVP matrix
        multiply(projection, model, mvp);

        // Use shader
        glUseProgram(shaderProgram);

        glUniformMatrix4fv(
            mvpLocation,
            1,
            GL_FALSE,
            mvp
        );

        // Draw cube
        glBindBuffer(GL_ARRAY_BUFFER, VBO);

        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);

        glVertexAttribPointer(
            0,
            3,
            GL_FLOAT,
            GL_FALSE,
            6 * sizeof(GLfloat),
            (void*)0
        );

        glVertexAttribPointer(
            1,
            3,
            GL_FLOAT,
            GL_FALSE,
            6 * sizeof(GLfloat),
            (void*)(3 * sizeof(GLfloat))
        );

        glDrawArrays(GL_TRIANGLES, 0, 36);

        // Display rendered frame
        SDL_GL_SwapWindow(window);

        SDL_Delay(10);
    }

    // Release graphics resources
    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);

    glDeleteBuffers(1, &VBO);
    glDeleteProgram(shaderProgram);

    // Close SDL
    SDL_GL_DeleteContext(context);
    SDL_DestroyWindow(window);
    SDL_Quit();

    cout << "3D Graphics Engine closed successfully."
         << endl;

    return 0;
}
