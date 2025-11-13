#include <GL/glut.h>
#include <iostream>
#include <vector>
#include <cmath>
#include <algorithm>
#include <sstream>  

struct Point3D {
    float x, y, z;
    Point3D(float x = 0, float y = 0, float z = 0) : x(x), y(y), z(z) {}
};

class BezierPatch {
private:
    std::vector<Point3D> controlPoints;
    std::vector<Point3D> vertices;
    std::vector<Point3D> normals;
    std::vector<int> indices;

    int resolution;
    int selectedControlPoint;

public:
    BezierPatch() : resolution(10), selectedControlPoint(0) {
        initializeControlPoints();
    }

    void initializeControlPoints() {
        // 4x4 grid of control points for bicubic Bezier patch
        controlPoints = {
            // Row 0
            Point3D(-1.5f, 0.0f, -1.5f), Point3D(-0.5f, 2.0f, -1.5f), Point3D(0.5f, 2.0f, -1.5f), Point3D(1.5f, 0.0f, -1.5f),
            // Row 1
            Point3D(-1.5f, 1.0f, -0.5f), Point3D(-0.5f, 3.0f, -0.5f), Point3D(0.5f, 3.0f, -0.5f), Point3D(1.5f, 1.0f, -0.5f),
            // Row 2
            Point3D(-1.5f, 1.0f, 0.5f), Point3D(-0.5f, 3.0f, 0.5f), Point3D(0.5f, 3.0f, 0.5f), Point3D(1.5f, 1.0f, 0.5f),
            // Row 3
            Point3D(-1.5f, 0.0f, 1.5f), Point3D(-0.5f, 2.0f, 1.5f), Point3D(0.5f, 2.0f, 1.5f), Point3D(1.5f, 0.0f, 1.5f)
        };
        tessellate();
    }

    float bernstein(int i, int n, float t) {
        // Binomial coefficient
        float binomial = 1.0f;
        for (int j = 1; j <= i; j++) {
            binomial *= float(n - j + 1) / float(j);
        }
        // Исправлено: явное преобразование в float
        return binomial * powf(t, i) * powf(1 - t, n - i);
    }

    Point3D evaluate(float u, float v) {
        Point3D result(0, 0, 0);
        for (int i = 0; i < 4; i++) {
            for (int j = 0; j < 4; j++) {
                float bu = bernstein(i, 3, u);
                float bv = bernstein(j, 3, v);
                int index = i * 4 + j;
                result.x += controlPoints[index].x * bu * bv;
                result.y += controlPoints[index].y * bu * bv;
                result.z += controlPoints[index].z * bu * bv;
            }
        }
        return result;
    }

    Point3D calculateNormal(float u, float v) {
        // Calculate partial derivatives for normal computation
        float du = 0.01f;
        float dv = 0.01f;

        Point3D p1 = evaluate(u, v);
        Point3D p2 = evaluate(u + du, v);
        Point3D p3 = evaluate(u, v + dv);

        Point3D du_vec = Point3D(p2.x - p1.x, p2.y - p1.y, p2.z - p1.z);
        Point3D dv_vec = Point3D(p3.x - p1.x, p3.y - p1.y, p3.z - p1.z);

        // Cross product for normal
        Point3D normal;
        normal.x = du_vec.y * dv_vec.z - du_vec.z * dv_vec.y;
        normal.y = du_vec.z * dv_vec.x - du_vec.x * dv_vec.z;
        normal.z = du_vec.x * dv_vec.y - du_vec.y * dv_vec.x;

        // Normalize
        float length = sqrtf(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
        if (length > 0) {
            normal.x /= length;
            normal.y /= length;
            normal.z /= length;
        }

        return normal;
    }

    void tessellate() {
        vertices.clear();
        normals.clear();
        indices.clear();

        // Iterative evaluation (not recursive)
        for (int i = 0; i <= resolution; i++) {
            float u = float(i) / resolution;
            for (int j = 0; j <= resolution; j++) {
                float v = float(j) / resolution;

                Point3D vertex = evaluate(u, v);
                Point3D normal = calculateNormal(u, v);

                vertices.push_back(vertex);
                normals.push_back(normal);
            }
        }

        // Create triangle indices
        for (int i = 0; i < resolution; i++) {
            for (int j = 0; j < resolution; j++) {
                int topLeft = i * (resolution + 1) + j;
                int topRight = topLeft + 1;
                int bottomLeft = (i + 1) * (resolution + 1) + j;
                int bottomRight = bottomLeft + 1;

                // First triangle
                indices.push_back(topLeft);
                indices.push_back(bottomLeft);
                indices.push_back(topRight);

                // Second triangle
                indices.push_back(topRight);
                indices.push_back(bottomLeft);
                indices.push_back(bottomRight);
            }
        }
    }

    void render() {
        // Draw the patch with flat shading
        glEnable(GL_LIGHTING);
        glShadeModel(GL_FLAT);

        glBegin(GL_TRIANGLES);
        for (size_t i = 0; i < indices.size(); i += 3) {
            // Use the normal of the first vertex for flat shading
            Point3D normal = normals[indices[i]];
            glNormal3f(normal.x, normal.y, normal.z);

            for (int j = 0; j < 3; j++) {
                Point3D vertex = vertices[indices[i + j]];
                glVertex3f(vertex.x, vertex.y, vertex.z);
            }
        }
        glEnd();

        // Draw control points
        glDisable(GL_LIGHTING);
        glPointSize(8.0f);
        glBegin(GL_POINTS);
        for (int i = 0; i < 16; i++) {
            if (i == selectedControlPoint) {
                glColor3f(1.0f, 1.0f, 0.0f); // Yellow for selected
            }
            else {
                glColor3f(1.0f, 0.0f, 0.0f); // Red for others
            }
            glVertex3f(controlPoints[i].x, controlPoints[i].y, controlPoints[i].z);
        }
        glEnd();
        glEnable(GL_LIGHTING);
    }

    void drawAxes() {
        glDisable(GL_LIGHTING);
        glLineWidth(3.0f);

        // X axis (red)
        glColor3f(1.0f, 0.0f, 0.0f);
        glBegin(GL_LINES);
        glVertex3f(0.0f, 0.0f, 0.0f);
        glVertex3f(1.0f, 0.0f, 0.0f);
        glEnd();

        // Y axis (green)
        glColor3f(0.0f, 1.0f, 0.0f);
        glBegin(GL_LINES);
        glVertex3f(0.0f, 0.0f, 0.0f);
        glVertex3f(0.0f, 1.0f, 0.0f);
        glEnd();

        // Z axis (blue)
        glColor3f(0.0f, 0.0f, 1.0f);
        glBegin(GL_LINES);
        glVertex3f(0.0f, 0.0f, 0.0f);
        glVertex3f(0.0f, 0.0f, 1.0f);
        glEnd();

        glEnable(GL_LIGHTING);
    }

    void selectControlPoint(int point) {
        selectedControlPoint = point % 16;
        if (selectedControlPoint < 0) selectedControlPoint += 16;
    }

    void moveControlPoint(float dx, float dy, float dz) {
        controlPoints[selectedControlPoint].x += dx;
        controlPoints[selectedControlPoint].y += dy;
        controlPoints[selectedControlPoint].z += dz;
        tessellate();
    }

    void setResolution(int res) {
        resolution = std::max(2, res);
        tessellate();
    }

    void increaseResolution() { setResolution(resolution + 1); }
    void decreaseResolution() { setResolution(resolution - 1); }

    int getSelectedControlPoint() const { return selectedControlPoint; }
    int getResolution() const { return resolution; }
};

class Camera {
private:
    float cameraDistance;
    float cameraAngleX, cameraAngleY;
    Point3D lookAt;

public:
    Camera() : cameraDistance(8.0f), cameraAngleX(45.0f), cameraAngleY(45.0f),
        lookAt(0.0f, 1.5f, 0.0f) {}

    void apply() {
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        gluPerspective(45.0f, 800.0f / 600.0f, 0.1f, 100.0f);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        float radX = cameraAngleX * 3.14159f / 180.0f;
        float radY = cameraAngleY * 3.14159f / 180.0f;

        float eyeX = cameraDistance * cosf(radY) * sinf(radX);
        float eyeY = cameraDistance * cosf(radX);
        float eyeZ = cameraDistance * sinf(radY) * sinf(radX);

        gluLookAt(eyeX, eyeY, eyeZ,
            lookAt.x, lookAt.y, lookAt.z,
            0.0f, 1.0f, 0.0f);
    }

    void rotate(float dx, float dy) {
        cameraAngleX += dy;
        cameraAngleY += dx;
    }

    void zoom(float delta) {
        cameraDistance += delta;
        cameraDistance = std::max(1.0f, std::min(20.0f, cameraDistance));
    }

    void reset() {
        cameraDistance = 8.0f;
        cameraAngleX = 45.0f;
        cameraAngleY = 45.0f;
    }
};

BezierPatch patch;
Camera camera;
bool antiAliasing = false;

std::string intToString(int value) {
    std::stringstream ss;
    ss << value;
    return ss.str();
}

std::string boolToString(bool value) {
    return value ? "ON" : "OFF";
}

void setupLighting() {
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);

    float lightAmbient[] = { 0.2f, 0.2f, 0.2f, 1.0f };
    float lightDiffuse[] = { 0.8f, 0.8f, 0.8f, 1.0f };
    float lightSpecular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    float lightPosition[] = { 0.0f, 5.0f, 5.0f, 1.0f };

    glLightfv(GL_LIGHT0, GL_AMBIENT, lightAmbient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, lightDiffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, lightSpecular);
    glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);

    float materialAmbient[] = { 0.8f, 0.8f, 0.8f, 1.0f };
    float materialDiffuse[] = { 0.9f, 0.9f, 0.9f, 1.0f };
    float materialSpecular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    float shininess = 100.0f;

    glMaterialfv(GL_FRONT, GL_AMBIENT, materialAmbient);
    glMaterialfv(GL_FRONT, GL_DIFFUSE, materialDiffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, materialSpecular);
    glMaterialf(GL_FRONT, GL_SHININESS, shininess);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    camera.apply();
    setupLighting();

    // Draw axes at origin
    patch.drawAxes();

    // Draw the Bezier patch
    patch.render();

    // Display info
    glDisable(GL_LIGHTING);
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, 800, 600, 0);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glColor3f(1, 1, 1);

    std::string info = "Control Point: " + intToString(patch.getSelectedControlPoint()) +
        " | Resolution: " + intToString(patch.getResolution()) +
        " | Anti-aliasing: " + boolToString(antiAliasing);

    glRasterPos2f(10, 20);
    for (char c : info) {
        glutBitmapCharacter(GLUT_BITMAP_9_BY_15, c);
    }

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_LIGHTING);

    glutSwapBuffers();
}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
}

void keyboard(unsigned char key, int x, int y) {
    float moveStep = 0.1f;

    switch (key) {
    case 27: exit(0); break; // ESC

        // Control point selection
    case '0': case '1': case '2': case '3':
    case '4': case '5': case '6': case '7':
    case '8': case '9':
        patch.selectControlPoint(key - '0');
        break;
    case 'a': patch.selectControlPoint(10); break;
    case 'b': patch.selectControlPoint(11); break;
    case 'c': patch.selectControlPoint(12); break;
    case 'd': patch.selectControlPoint(13); break;
    case 'e': patch.selectControlPoint(14); break;
    case 'f': patch.selectControlPoint(15); break;

        // Control point movement
    case 'x': patch.moveControlPoint(moveStep, 0, 0); break;
    case 'X': patch.moveControlPoint(-moveStep, 0, 0); break;
    case 'y': patch.moveControlPoint(0, moveStep, 0); break;
    case 'Y': patch.moveControlPoint(0, -moveStep, 0); break;
    case 'z': patch.moveControlPoint(0, 0, moveStep); break;
    case 'Z': patch.moveControlPoint(0, 0, -moveStep); break;

        // Resolution control
    case '+': case '=': patch.increaseResolution(); break;
    case '-': case '_': patch.decreaseResolution(); break;

        // View control
    case 'r': case 'R': camera.reset(); break;
    case 's': case 'S':
        antiAliasing = !antiAliasing;
        if (antiAliasing) {
            glEnable(GL_LINE_SMOOTH);
            glEnable(GL_POLYGON_SMOOTH);
            glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
            glHint(GL_POLYGON_SMOOTH_HINT, GL_NICEST);
        }
        else {
            glDisable(GL_LINE_SMOOTH);
            glDisable(GL_POLYGON_SMOOTH);
        }
        break;
    }

    glutPostRedisplay();
}

void specialKeys(int key, int x, int y) {
    switch (key) {
    case GLUT_KEY_LEFT: camera.rotate(-5, 0); break;
    case GLUT_KEY_RIGHT: camera.rotate(5, 0); break;
    case GLUT_KEY_UP: camera.rotate(0, -5); break;
    case GLUT_KEY_DOWN: camera.rotate(0, 5); break;
    case GLUT_KEY_PAGE_UP: camera.zoom(-0.5f); break;
    case GLUT_KEY_PAGE_DOWN: camera.zoom(0.5f); break;
    }
    glutPostRedisplay();
}

void init() {
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);

    glEnable(GL_NORMALIZE);
    glEnable(GL_COLOR_MATERIAL);
}

void printControls() {
    std::cout << "\n=== Controls of the project ===" << std::endl;
    std::cout << "0-9, A-F: Select control point (0-15)" << std::endl;
    std::cout << "x/X: Move selected point in X axis" << std::endl;
    std::cout << "y/Y: Move selected point in Y axis" << std::endl;
    std::cout << "z/Z: Move selected point in Z axis" << std::endl;
    std::cout << "+/-: Increase/decrease tessellation resolution" << std::endl;
    std::cout << "Arrow keys: Rotate camera" << std::endl;
    std::cout << "Page Up/Down: Zoom in/out" << std::endl;
    std::cout << "R: Reset view" << std::endl;
    std::cout << "S: Toggle anti-aliasing" << std::endl;
    std::cout << "ESC: Exit" << std::endl;
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 600);
    glutCreateWindow("Bezier Patch");

    init();

    glutDisplayFunc(display);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);

    printControls();

    glutMainLoop();
    return 0;
}