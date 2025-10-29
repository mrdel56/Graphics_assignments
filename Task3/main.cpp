#include <GL/glut.h>
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <math.h>

// Structure for line
struct Line {
    float x1, y1, x2, y2;
    bool visible;
    float clipX1, clipY1, clipX2, clipY2;
};

// Global variables
float xmin = 150.0, ymin = 150.0;
float xmax = 450.0, ymax = 350.0;
std::vector<Line> lines;
int inputMode = 0; // 0: waiting, 1-4: entering coordinates
float tempX1, tempY1, tempX2, tempY2;
char inputBuffer[20] = "";
int bufferPos = 0;
bool showClipped = true;
bool showOriginal = true;

// Display text
void drawText(const char* text, int x, int y) {
    glColor3f(1.0, 1.0, 1.0);
    glRasterPos2i(x, y);
    for (int i = 0; text[i] != '\0'; i++) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, text[i]);
    }
}

// Liang-Barsky Line Clipping Algorithm
bool liangBarskyClip(float x1, float y1, float x2, float y2,
                     float &clipX1, float &clipY1, float &clipX2, float &clipY2) {
    float dx = x2 - x1;
    float dy = y2 - y1;

    // Parameters p and q for 4 boundaries
    float p[4], q[4];

    // Left, Right, Bottom, Top
    p[0] = -dx;  q[0] = x1 - xmin;  // Left
    p[1] = dx;   q[1] = xmax - x1;  // Right
    p[2] = -dy;  q[2] = y1 - ymin;  // Bottom
    p[3] = dy;   q[3] = ymax - y1;  // Top

    float t1 = 0.0, t2 = 1.0;

    // Check each boundary
    for (int i = 0; i < 4; i++) {
        if (p[i] == 0) {
            // Line is parallel to boundary
            if (q[i] < 0) {
                // Line is outside this boundary
                return false;
            }
        } else {
            float t = q[i] / p[i];

            if (p[i] < 0) {
                // Line is entering this boundary
                if (t > t1) {
                    t1 = t;
                }
            } else {
                // Line is exiting this boundary
                if (t < t2) {
                    t2 = t;
                }
            }
        }
    }

    // Check if line is visible
    if (t1 > t2) {
        return false;  // Line is completely outside
    }

    // Calculate clipped endpoints
    clipX1 = x1 + t1 * dx;
    clipY1 = y1 + t1 * dy;
    clipX2 = x1 + t2 * dx;
    clipY2 = y1 + t2 * dy;

    return true;
}

// Draw clipping window
void drawClippingWindow() {
    glColor3f(1.0, 1.0, 1.0);  // White
    glLineWidth(2.0);
    glBegin(GL_LINE_LOOP);
    glVertex2f(xmin, ymin);
    glVertex2f(xmax, ymin);
    glVertex2f(xmax, ymax);
    glVertex2f(xmin, ymax);
    glEnd();
    glLineWidth(1.0);
}

// Draw all lines
void drawLines() {
    for (size_t i = 0; i < lines.size(); i++) {
        Line &line = lines[i];

        // Draw original line in gray (dashed)
        if (showOriginal) {
            glColor3f(0.5, 0.5, 0.5);  // Gray
            glEnable(GL_LINE_STIPPLE);
            glLineStipple(2, 0x00FF);
            glBegin(GL_LINES);
            glVertex2f(line.x1, line.y1);
            glVertex2f(line.x2, line.y2);
            glEnd();
            glDisable(GL_LINE_STIPPLE);
        }

        // Draw clipped portion
        if (line.visible && showClipped) {
            glColor3f(0.0, 1.0, 0.0);  // Green for clipped portion
            glLineWidth(2.0);
            glBegin(GL_LINES);
            glVertex2f(line.clipX1, line.clipY1);
            glVertex2f(line.clipX2, line.clipY2);
            glEnd();
            glLineWidth(1.0);

            // Draw endpoints of clipped line
            glColor3f(1.0, 1.0, 0.0);  // Yellow
            glPointSize(5.0);
            glBegin(GL_POINTS);
            glVertex2f(line.clipX1, line.clipY1);
            glVertex2f(line.clipX2, line.clipY2);
            glEnd();
            glPointSize(1.0);
        }

        // Draw original endpoints
        if (showOriginal) {
            glColor3f(1.0, 0.0, 0.0);  // Red
            glPointSize(5.0);
            glBegin(GL_POINTS);
            glVertex2f(line.x1, line.y1);
            glVertex2f(line.x2, line.y2);
            glEnd();
            glPointSize(1.0);
        }
    }
}

// Display callback
void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    // Display instructions
    drawText("=== Task 3: Liang-Barsky Line Clipping Algorithm ===", 10, 580);
    drawText("'n': New Line | 'c': Clear | 'w': Adjust Window | 't': Toggle Views", 10, 560);

    char info[200];
    sprintf(info, "Lines: %d | Window: (%.0f,%.0f) to (%.0f,%.0f) | Original: %s | Clipped: %s",
            (int)lines.size(), xmin, ymin, xmax, ymax,
            showOriginal ? "ON" : "OFF", showClipped ? "ON" : "OFF");
    drawText(info, 10, 540);

    // Show input state
    if (inputMode > 0) {
        glColor3f(1.0, 1.0, 0.0);
        const char* prompts[] = {"", "Enter X1: ", "Enter Y1: ", "Enter X2: ", "Enter Y2: "};
        char inputPrompt[100];
        sprintf(inputPrompt, "%s%s_", prompts[inputMode], inputBuffer);
        drawText(inputPrompt, 10, 520);
    }

    // Display legend
    glColor3f(0.7, 0.7, 0.7);
    drawText("Legend:", 10, 80);
    glColor3f(1.0, 1.0, 1.0);
    drawText("White: Clipping Window", 20, 60);
    glColor3f(0.5, 0.5, 0.5);
    drawText("Gray (dashed): Original Lines", 20, 40);
    glColor3f(0.0, 1.0, 0.0);
    drawText("Green: Clipped Portions", 20, 20);

    // Draw clipping window
    drawClippingWindow();

    // Draw all lines
    drawLines();

    // Display statistics
    int inside = 0, outside = 0, partial = 0;
    for (size_t i = 0; i < lines.size(); i++) {
        if (lines[i].visible) {
            // Check if fully inside
            if (lines[i].x1 >= xmin && lines[i].x1 <= xmax &&
                lines[i].y1 >= ymin && lines[i].y1 <= ymax &&
                lines[i].x2 >= xmin && lines[i].x2 <= xmax &&
                lines[i].y2 >= ymin && lines[i].y2 <= ymax) {
                inside++;
            } else {
                partial++;
            }
        } else {
            outside++;
        }
    }

    sprintf(info, "Inside: %d | Partial: %d | Outside: %d", inside, partial, outside);
    drawText(info, 10, 500);

    glFlush();
    glutSwapBuffers();
}

// Process input when Enter is pressed
void processInput() {
    if (bufferPos == 0) return;

    float value = atof(inputBuffer);

    switch(inputMode) {
        case 1:
            tempX1 = value;
            inputMode = 2;
            printf("X1 = %.1f, now enter Y1\n", value);
            break;
        case 2:
            tempY1 = value;
            inputMode = 3;
            printf("Y1 = %.1f, now enter X2\n", value);
            break;
        case 3:
            tempX2 = value;
            inputMode = 4;
            printf("X2 = %.1f, now enter Y2\n", value);
            break;
        case 4:
            tempY2 = value;
            inputMode = 0;
            printf("Y2 = %.1f\n", value);

            // Create new line and apply clipping
            Line newLine;
            newLine.x1 = tempX1;
            newLine.y1 = tempY1;
            newLine.x2 = tempX2;
            newLine.y2 = tempY2;

            newLine.visible = liangBarskyClip(newLine.x1, newLine.y1, newLine.x2, newLine.y2,
                                              newLine.clipX1, newLine.clipY1,
                                              newLine.clipX2, newLine.clipY2);

            lines.push_back(newLine);

            if (newLine.visible) {
                printf("Line %d added and clipped: (%.1f,%.1f)-(%.1f,%.1f) -> (%.1f,%.1f)-(%.1f,%.1f)\n",
                       (int)lines.size(), newLine.x1, newLine.y1, newLine.x2, newLine.y2,
                       newLine.clipX1, newLine.clipY1, newLine.clipX2, newLine.clipY2);
            } else {
                printf("Line %d added but completely outside clipping window\n", (int)lines.size());
            }
            break;
    }

    bufferPos = 0;
    inputBuffer[0] = '\0';
    glutPostRedisplay();
}

// Keyboard callback
void keyboard(unsigned char key, int x, int y) {
    // Handle numeric input when in input mode
    if (inputMode > 0) {
        if ((key >= '0' && key <= '9') || key == '.') {
            if (bufferPos < 19) {
                inputBuffer[bufferPos++] = key;
                inputBuffer[bufferPos] = '\0';
                glutPostRedisplay();
            }
            return;
        } else if (key == '-' && bufferPos == 0) {
            inputBuffer[bufferPos++] = '-';
            inputBuffer[bufferPos] = '\0';
            glutPostRedisplay();
            return;
        } else if (key == 8 || key == 127) { // Backspace
            if (bufferPos > 0) {
                bufferPos--;
                inputBuffer[bufferPos] = '\0';
                glutPostRedisplay();
            }
            return;
        } else if (key == 13 || key == '\r') { // Enter
            processInput();
            return;
        } else if (key == 27) { // ESC - cancel input
            inputMode = 0;
            bufferPos = 0;
            inputBuffer[0] = '\0';
            printf("Input cancelled\n");
            glutPostRedisplay();
            return;
        }
    }

    // Normal keyboard commands
    switch(key) {
        case 'n':
        case 'N':
            // Start new line input
            inputMode = 1;
            bufferPos = 0;
            inputBuffer[0] = '\0';
            printf("\n=== New Line Entry ===\n");
            printf("Enter X1 coordinate: ");
            break;

        case 'c':
        case 'C':
            // Clear all lines
            lines.clear();
            printf("All lines cleared\n");
            break;

        case 't':
        case 'T':
            // Toggle view mode
            if (showOriginal && showClipped) {
                showOriginal = false;
                printf("View: Clipped only\n");
            } else if (!showOriginal && showClipped) {
                showOriginal = true;
                showClipped = false;
                printf("View: Original only\n");
            } else {
                showOriginal = true;
                showClipped = true;
                printf("View: Both\n");
            }
            break;

        case 'w':
        case 'W':
            // Adjust clipping window
            printf("\nAdjust Clipping Window:\n");
            printf("Current: (%.0f,%.0f) to (%.0f,%.0f)\n", xmin, ymin, xmax, ymax);
            printf("Enter xmin ymin xmax ymax: ");
            scanf("%f %f %f %f", &xmin, &ymin, &xmax, &ymax);

            // Re-clip all lines
            for (size_t i = 0; i < lines.size(); i++) {
                lines[i].visible = liangBarskyClip(lines[i].x1, lines[i].y1,
                                                   lines[i].x2, lines[i].y2,
                                                   lines[i].clipX1, lines[i].clipY1,
                                                   lines[i].clipX2, lines[i].clipY2);
            }
            printf("Window updated and all lines re-clipped\n");
            break;

        case '1':
            // Test case 1: Line fully inside
            {
                Line test;
                test.x1 = 200; test.y1 = 200;
                test.x2 = 400; test.y2 = 300;
                test.visible = liangBarskyClip(test.x1, test.y1, test.x2, test.y2,
                                               test.clipX1, test.clipY1,
                                               test.clipX2, test.clipY2);
                lines.push_back(test);
                printf("Test 1: Line fully inside window\n");
            }
            break;

        case '2':
            // Test case 2: Line fully outside
            {
                Line test;
                test.x1 = 50; test.y1 = 50;
                test.x2 = 100; test.y2 = 100;
                test.visible = liangBarskyClip(test.x1, test.y1, test.x2, test.y2,
                                               test.clipX1, test.clipY1,
                                               test.clipX2, test.clipY2);
                lines.push_back(test);
                printf("Test 2: Line fully outside window\n");
            }
            break;

        case '3':
            // Test case 3: Line partially intersecting
            {
                Line test;
                test.x1 = 100; test.y1 = 250;
                test.x2 = 500; test.y2 = 250;
                test.visible = liangBarskyClip(test.x1, test.y1, test.x2, test.y2,
                                               test.clipX1, test.clipY1,
                                               test.clipX2, test.clipY2);
                lines.push_back(test);
                printf("Test 3: Line partially intersecting (horizontal)\n");
            }
            break;

        case '4':
            // Test case 4: Diagonal line clipping
            {
                Line test;
                test.x1 = 100; test.y1 = 100;
                test.x2 = 500; test.y2 = 400;
                test.visible = liangBarskyClip(test.x1, test.y1, test.x2, test.y2,
                                               test.clipX1, test.clipY1,
                                               test.clipX2, test.clipY2);
                lines.push_back(test);
                printf("Test 4: Diagonal line clipping\n");
            }
            break;

        case '5':
            // Test case 5: All test cases
            keyboard('1', 0, 0);
            keyboard('2', 0, 0);
            keyboard('3', 0, 0);
            keyboard('4', 0, 0);
            printf("Test 5: All test cases loaded\n");
            break;

        case 'q':
        case 'Q':
        case 27: // ESC (when not in input mode)
            printf("Exiting...\n");
            exit(0);
            break;
    }

    glutPostRedisplay();
}

// Special keys
void specialKeys(int key, int x, int y) {
    float step = 10.0;
    switch(key) {
        case GLUT_KEY_UP:
            ymin += step;
            ymax += step;
            printf("Window moved up\n");
            break;
        case GLUT_KEY_DOWN:
            ymin -= step;
            ymax -= step;
            printf("Window moved down\n");
            break;
        case GLUT_KEY_RIGHT:
            xmin += step;
            xmax += step;
            printf("Window moved right\n");
            break;
        case GLUT_KEY_LEFT:
            xmin -= step;
            xmax -= step;
            printf("Window moved left\n");
            break;
    }

    // Re-clip all lines after window change
    for (size_t i = 0; i < lines.size(); i++) {
        lines[i].visible = liangBarskyClip(lines[i].x1, lines[i].y1,
                                           lines[i].x2, lines[i].y2,
                                           lines[i].clipX1, lines[i].clipY1,
                                           lines[i].clipX2, lines[i].clipY2);
    }

    glutPostRedisplay();
}

// Initialize
void init() {
    glClearColor(0.0, 0.0, 0.0, 1.0);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, 640.0, 0.0, 600.0);
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char** argv) {
    printf("=====================================================\n");
    printf("  Task 3: Liang-Barsky Line Clipping Algorithm\n");
    printf("=====================================================\n\n");

    printf("FEATURES:\n");
    printf("  - Parametric line clipping using Liang-Barsky\n");
    printf("  - Multiple line segments support\n");
    printf("  - Original lines (gray dashed) vs Clipped (green)\n");
    printf("  - Handles all cases: inside, outside, partial\n\n");

    printf("KEYBOARD CONTROLS:\n");
    printf("  'n' : Add new line (sequential input)\n");
    printf("  'c' : Clear all lines\n");
    printf("  't' : Toggle view (both/clipped/original)\n");
    printf("  'w' : Adjust clipping window\n");
    printf("  '1-4' : Load test cases\n");
    printf("  '5' : Load all test cases\n");
    printf("  Arrow Keys: Move clipping window\n");
    printf("  'q' or ESC : Quit\n\n");

    printf("TEST CASES:\n");
    printf("  1: Line fully inside window\n");
    printf("  2: Line fully outside window\n");
    printf("  3: Line partially intersecting (horizontal)\n");
    printf("  4: Diagonal line clipping\n\n");

    printf("Press 'n' to add lines or '1-5' for test cases.\n\n");

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(640, 600);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Task 3 - Liang-Barsky Line Clipping");

    init();

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);

    glutMainLoop();
    return 0;
}
