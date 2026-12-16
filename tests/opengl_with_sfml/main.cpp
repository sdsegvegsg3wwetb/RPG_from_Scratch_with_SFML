#include <SFML/Window.hpp>
#include <SFML/OpenGL.hpp>

#include <iostream>
#include <cmath>

// CONFIGURATION

constexpr unsigned int WINDOW_WIDTH = 1000;
constexpr unsigned int WINDOW_HEIGHT = 700;

constexpr float PI = 3.14159265359f;

constexpr float CAMERA_RADIUS = 4.0f;
constexpr float CAMERA_HEIGHT = 1.5f;
constexpr float CAMERA_SPEED = 0.5f;

constexpr float CUBE_SIZE = 0.7f;

// CUBE

void drawCube()
{
    float s = CUBE_SIZE;

    glBegin(GL_QUADS);

    // Front
    glNormal3f(0, 0, 1);

    glVertex3f(-s, -s, s);
    glVertex3f( s, -s, s);
    glVertex3f( s,  s, s);
    glVertex3f(-s,  s, s);

    // Back
    glNormal3f(0, 0, -1);

    glVertex3f( s, -s, -s);
    glVertex3f(-s, -s, -s);
    glVertex3f(-s,  s, -s);
    glVertex3f( s,  s, -s);

    // Right
    glNormal3f(1, 0, 0);

    glVertex3f(s, -s, s);
    glVertex3f(s, -s, -s);
    glVertex3f(s, s, -s);
    glVertex3f(s, s, s);

    // Left
    glNormal3f(-1, 0, 0);

    glVertex3f(-s, -s, -s);
    glVertex3f(-s, -s, s);
    glVertex3f(-s, s, s);
    glVertex3f(-s, s, -s);

    // Top
    glNormal3f(0, 1, 0);

    glVertex3f(-s, s, s);
    glVertex3f(s, s, s);
    glVertex3f(s, s, -s);
    glVertex3f(-s, s, -s);

    // Bottom
    glNormal3f(0, -1, 0);

    glVertex3f(-s, -s, -s);
    glVertex3f(s, -s, -s);
    glVertex3f(s, -s, s);
    glVertex3f(-s, -s, s);

    glEnd();
}

// LIGHTING
void setupLighting()
{
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    glEnable(GL_NORMALIZE);

    glEnable(GL_COLOR_MATERIAL);

    glColorMaterial(
        GL_FRONT_AND_BACK,
        GL_AMBIENT_AND_DIFFUSE
    );

    GLfloat ambient[] = {
        0.08f, 0.08f, 0.12f, 1.0f
    };

    GLfloat diffuse[] = {
        1.0f, 0.95f, 0.85f, 1.0f
    };

    GLfloat specular[] = {
        1.0f, 1.0f, 1.0f, 1.0f
    };

    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);

    GLfloat materialSpecular[] = {
        1.0f, 1.0f, 1.0f, 1.0f
    };

    glMaterialfv(
        GL_FRONT_AND_BACK,
        GL_SPECULAR,
        materialSpecular
    );

    glMaterialf(
        GL_FRONT_AND_BACK,
        GL_SHININESS,
        64.0f
    );
}

// PERSPECTIVE

void setupProjection(
    unsigned int width,
    unsigned int height
)
{
    if (width == 0 || height == 0)
        return;

    glViewport(0, 0, width, height);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    float aspect = float(width) / float(height);

    float fov = 45.0f * PI / 180.0f;

    float nearPlane = 0.1f;
    float farPlane = 100.0f;

    float top = nearPlane * std::tan(fov * 0.5f);
    float right = top * aspect;

    glFrustum(
        -right,
        right,
        -top,
        top,
        nearPlane,
        farPlane
    );

    glMatrixMode(GL_MODELVIEW);
}

// ============================================================
// CAMERA
// ============================================================

void setupCamera(float angle)
{
    const float radius = 6.0f;
    const float height = 2.0f;

    // Camera position on a horizontal circle
    float camX = std::sin(angle) * radius;
    float camY = height;
    float camZ = std::cos(angle) * radius;

    // Direction from camera to cube center (origin)
    float fx = -camX;
    float fy = -camY;
    float fz = -camZ;

    // Normalize forward
    float fl = std::sqrt(fx * fx + fy * fy + fz * fz);
    fx /= fl;
    fy /= fl;
    fz /= fl;

    // World up
    float upX = 0.0f;
    float upY = 1.0f;
    float upZ = 0.0f;

    // Right = forward cross up
    float rx = fy * upZ - fz * upY;
    float ry = fz * upX - fx * upZ;
    float rz = fx * upY - fy * upX;

    float rl = std::sqrt(rx * rx + ry * ry + rz * rz);
    rx /= rl;
    ry /= rl;
    rz /= rl;

    // Corrected up = right cross forward
    float ux = ry * fz - rz * fy;
    float uy = rz * fx - rx * fz;
    float uz = rx * fy - ry * fx;

    // OpenGL column-major view matrix
    float view[16] = {
         rx,  ux, -fx, 0.0f,
         ry,  uy, -fy, 0.0f,
         rz,  uz, -fz, 0.0f,
         0.0f, 0.0f, 0.0f, 1.0f
    };

    glMatrixMode(GL_MODELVIEW);
    glLoadMatrixf(view);
    glTranslatef(-camX, -camY, -camZ);
}

// MAIN

int main()
{
    // WINDOW

    sf::ContextSettings settings;

    settings.depthBits = 24;
    settings.stencilBits = 8;

    // Windows native OpenGL 1.1 pipeline
    settings.majorVersion = 2;
    settings.minorVersion = 1;

    sf::Window window(
        sf::VideoMode({
            WINDOW_WIDTH,
            WINDOW_HEIGHT
        }),
        "3D Camera Orbit Test",
        sf::Style::Default,
        sf::State::Windowed,
        settings
    );

    window.setVerticalSyncEnabled(true);
    window.setActive(true);

    std::cout << "OpenGL version: "
              << glGetString(GL_VERSION)
              << '\n';

    // --------------------------------------------------------
    // OPENGL INITIALIZATION
    // --------------------------------------------------------

    glEnable(GL_DEPTH_TEST);

    glEnable(GL_NORMALIZE);

    glShadeModel(GL_SMOOTH);

    setupLighting();

    setupProjection(
        WINDOW_WIDTH,
        WINDOW_HEIGHT
    );

    sf::Clock clock;

    bool running = true;

    // --------------------------------------------------------
    // MAIN LOOP
    // --------------------------------------------------------

    while (running)
    {
        // EVENTS
        while (auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                running = false;
            }

            if (auto* resized =
                event->getIf<sf::Event::Resized>())
            {
                setupProjection(
                    resized->size.x,
                    resized->size.y
                );
            }
        }

        // TIME
        float time =
            clock.getElapsedTime().asSeconds();

        // CLEAR
        glClearColor(
            0.015f,
            0.02f,
            0.045f,
            1.0f
        );

        glClear(
            GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT
        );

        // ----------------------------------------------------
        // CAMERA
        // ----------------------------------------------------

        setupCamera(time);

        // ----------------------------------------------------
        // LIGHT
        // ----------------------------------------------------

        // Fixed world-space light position.
        // Set after the camera transformation.

        GLfloat lightPosition[] = {
            -2.0f,
             4.0f,
             2.0f,
             1.0f
        };

        glLightfv(
            GL_LIGHT0,
            GL_POSITION,
            lightPosition
        );

        // ----------------------------------------------------
        // CUBE
        // ----------------------------------------------------

        // No rotation or translation.
        // Cube stays at world origin.

        glColor3f(
            0.15f,
            0.45f,
            1.0f
        );

        drawCube();

        // ----------------------------------------------------
        // DISPLAY
        // ----------------------------------------------------

        window.display();
    }

    return 0;
}
