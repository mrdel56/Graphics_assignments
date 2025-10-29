#include <GL/glut.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

// Global variables
int x1_g = -1, y1_g = -1, x2_g = -1, y2_g = -1;
float lineWidth = 1.0;
int inputMode = 0; // 0: waiting, 1: entering x1, 2: entering y1, 3: entering x2, 4: entering y2
int drawMode = 1; // 1: Standard, 2: Thick 4-way, 3: Thick 8-way
bool showGrid = false;
bool showInfo = true;
char inputBuffer[20] = "";
int bufferPos = 0;

// Put pixel function
void putPixel(int x, int y, float r, float g, float b) {
    glColor3f(r, g, b);
    glBegin(GL_POINTS);
    glVertex2i(x, y);
    glEnd();
}

// Standard Bresenham - handles all slopes
void bresenham_standard(int x0, int y0, int x1, int y1, float r, float g, float b) {
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;
    int x = x0;
    int y = y0;

    while (true) {
        putPixel(x, y, r, g, b);

        if (x == x1 && y == y1) break;

        int e2 = 2 * err;

        if (e2 > -dy) {
            err -= dy;
            x += sx;
        }

        if (e2 < dx) {
            err += dx;
            y += sy;
        }
    }
}

// Thick line using 4-way symmetry (perpendicular offset)
void bresenham_thick_4way(int x0, int y0, int x1, int y1, float width) {
    int dx = x1 - x0;
    int dy = y1 - y0;
    float length = sqrt(dx * dx + dy * dy);

    if (length == 0) return;

    // Calculate perpendicular offsets
    float perpX = -dy / length;
    float perpY = dx / length;

    float halfWidth = width / 2.0;

    // Draw parallel lines using perpendicular offsets
    for (float offset = -halfWidth; offset <= halfWidth; offset += 0.5) {
        int offsetX = (int)(offset * perpX);
        int offsetY = (int)(offset * perpY);

        bresenham_standard(
            x0 + offsetX, y0 + offsetY,
            x1 + offsetX, y1 + offsetY,
            1.0, 0.0, 0.0
        );
    }
}

// Thick line using 8-way symmetry (fill method)
void bresenham_thick_8way(int x0, int y0, int x1, int y1, float width) {
    int dx = abs(x1 - x0);
    int dy = abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;
    int sy = (y0 < y1) ? 1 : -1;
    int err = dx - dy;
    int x = x0;
    int y = y0;

    float radius = width / 2.0;
    int r = (int)radius;

    while (true) {
        // Draw circular region at each point for smooth thickness
        for (int i = -r; i <= r; i++) {
            for (int j = -r; j <= r; j++) {
                if (i * i + j * j <= radius * radius) {
                    putPixel(x + i, y + j, 1.0, 0.0, 0.0);
                }
            }
        }

        if (x == x1 && y == y1) break;

        int e2 = 2 * err;

        if (e2 > -dy) {
            err -= dy;
            x += sx;
        }

        if (e2 < dx) {
            err += dx;
            y += sy;
        }
    }
}

// Draw grid
void drawGrid() {
    glColor3f(0.2, 0.2, 0.2);
    glBegin(GL_LINES);

    for (int i = 0; i <= 640; i += 40) {
        glVertex2i(i, 0);
        glVertex2i(i, 480);
    }

    for (int i = 0; i <= 480; i += 40) {
        glVertex2i(0, i);
        glVertex2i(640, i);
    }
    glEnd();

    // Draw axes
    glColor3f(0.5, 0.5, 0.5);
    glBegin(GL_LINES);
    glVertex2i(320, 0);
    glVertex2i(320, 480);
    glVertex2i(0, 240);
    glVertex2i(640, 240);
    glEnd();
}

// Display text
void drawText(const char* text, int x, int y) {
    glColor3f(1.0, 1.0, 1.0);
    glRasterPos2i(x, y);
    for (int i = 0; text[i] != '\0'; i++) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, text[i]);
    }
}

// Display callback
void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    // Draw grid if enabled
    if (showGrid) {
        drawGrid();
    }

    if (showInfo) {
        // Display instructions
        drawText("=== Bresenham Line Drawing - Keyboard Control ===", 10, 465);
        drawText("'n': New Line | 't': Mode | 'w/s': Width +/- | 'g': Grid | 'c': Clear", 10, 445);

        char info[150];
        sprintf(info, "Mode: %s | Width: %.1f",
                drawMode == 1 ? "Standard" :
                drawMode == 2 ? "Thick 4-Way Symmetry" : "Thick 8-Way Symmetry",
                lineWidth);
        drawText(info, 10, 425);

        // Show input state
        if (inputMode > 0) {
            glColor3f(1.0, 1.0, 0.0);
            const char* prompts[] = {"", "Enter X1: ", "Enter Y1: ", "Enter X2: ", "Enter Y2: "};
            char inputPrompt[100];
            sprintf(inputPrompt, "%s%s_", prompts[inputMode], inputBuffer);
            drawText(inputPrompt, 10, 405);
        }

        // Display current points
        if (x1_g != -1 && y1_g != -1) {
            sprintf(info, "P1: (%d, %d)", x1_g, y1_g);
            drawText(info, 10, 385);
        }

        if (x2_g != -1 && y2_g != -1) {
            sprintf(info, "P2: (%d, %d)", x2_g, y2_g);
            drawText(info, 10, 365);

            // Display line properties
            int dx = x2_g - x1_g;
            int dy = y2_g - y1_g;
            if (dx == 0) {
                sprintf(info, "Type: Vertical Line");
            } else if (dy == 0) {
                sprintf(info, "Type: Horizontal Line");
            } else {
                float slope = (float)dy / dx;
                sprintf(info, "Type: Slope = %.2f", slope);
            }
            drawText(info, 10, 345);
        }

        // Help text
        glColor3f(0.7, 0.7, 0.7);
        drawText("Press '?' for quick test cases", 10, 20);
    }

    // Draw endpoints
    if (x1_g != -1 && y1_g != -1) {
        glColor3f(0.0, 1.0, 0.0);
        glPointSize(7.0);
        glBegin(GL_POINTS);
        glVertex2i(x1_g, y1_g);
        glEnd();
        glPointSize(1.0);
    }

    if (x2_g != -1 && y2_g != -1) {
        glColor3f(0.0, 0.0, 1.0);
        glPointSize(7.0);
        glBegin(GL_POINTS);
        glVertex2i(x2_g, y2_g);
        glEnd();
        glPointSize(1.0);
    }

    // Draw line based on mode
    if (x1_g != -1 && y1_g != -1 && x2_g != -1 && y2_g != -1) {
        glPointSize(1.0);

        switch(drawMode) {
            case 1:
                bresenham_standard(x1_g, y1_g, x2_g, y2_g, 1.0, 0.0, 0.0);
                break;
            case 2:
                bresenham_thick_4way(x1_g, y1_g, x2_g, y2_g, lineWidth);
                break;
            case 3:
                bresenham_thick_8way(x1_g, y1_g, x2_g, y2_g, lineWidth);
                break;
        }
    }

    glFlush();
    glutSwapBuffers();
}

// Process input when Enter is pressed
void processInput() {
    if (bufferPos == 0) return;

    int value = atoi(inputBuffer);

    switch(inputMode) {
        case 1:
            x1_g = value;
            inputMode = 2;
            printf("X1 = %d, now enter Y1\n", value);
            break;
        case 2:
            y1_g = value;
            inputMode = 3;
            printf("Y1 = %d, now enter X2\n", value);
            break;
        case 3:
            x2_g = value;
            inputMode = 4;
            printf("X2 = %d, now enter Y2\n", value);
            break;
        case 4:
            y2_g = value;
            inputMode = 0;
            printf("Y2 = %d, line complete!\n", value);
            printf("Drawing line from (%d,%d) to (%d,%d)\n", x1_g, y1_g, x2_g, y2_g);
            break;
    }

    bufferPos = 0;
    inputBuffer[0] = '\0';
    glutPostRedisplay();
}

// Keyboard callback - FIXED VERSION
void keyboard(unsigned char key, int x, int y) {
    // Handle numeric input when in input mode
    if (inputMode > 0) {
        if (key >= '0' && key <= '9') {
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
            x1_g = y1_g = x2_g = y2_g = -1;
            inputMode = 1;
            bufferPos = 0;
            inputBuffer[0] = '\0';
            printf("\n=== New Line Entry ===\n");
            printf("Enter X1 coordinate: ");
            break;

        case 't':
        case 'T':
            // Toggle draw mode
            drawMode = (drawMode % 3) + 1;
            printf("Mode: %s\n",
                   drawMode == 1 ? "Standard" :
                   drawMode == 2 ? "Thick 4-Way Symmetry" : "Thick 8-Way Symmetry");
            break;

        case 'w':
        case 'W':
            // Increase width
            lineWidth += 2.0;
            if (lineWidth > 50.0) lineWidth = 50.0;
            printf("Width increased: %.1f\n", lineWidth);
            break;

        case 's':
        case 'S':
            // Decrease width
            lineWidth -= 2.0;
            if (lineWidth < 1.0) lineWidth = 1.0;
            printf("Width decreased: %.1f\n", lineWidth);
            break;

        case '+':
        case '=':
            // Alternative: Increase width
            lineWidth += 1.0;
            if (lineWidth > 50.0) lineWidth = 50.0;
            printf("Width: %.1f (+)\n", lineWidth);
            break;

        case '-':
        case '_':
            // Alternative: Decrease width (only when not in input mode)
            lineWidth -= 1.0;
            if (lineWidth < 1.0) lineWidth = 1.0;
            printf("Width: %.1f (-)\n", lineWidth);
            break;

        case 'g':
        case 'G':
            // Toggle grid
            showGrid = !showGrid;
            printf("Grid: %s\n", showGrid ? "ON" : "OFF");
            break;

        case 'c':
        case 'C':
            // Clear
            x1_g = y1_g = x2_g = y2_g = -1;
            inputMode = 0;
            bufferPos = 0;
            printf("Cleared\n");
            break;

        case 'i':
        case 'I':
            // Toggle info
            showInfo = !showInfo;
            break;

        case '?':
        case '/':
            // Show test menu
            printf("\n=== Quick Test Cases ===\n");
            printf("1: Horizontal line (standard)\n");
            printf("2: Vertical line (standard)\n");
            printf("3: Diagonal 45° (standard)\n");
            printf("4: Positive gentle slope\n");
            printf("5: Negative steep slope\n");
            printf("6: Horizontal thick (4-way)\n");
            printf("7: Diagonal thick (8-way)\n");
            printf("Press number to run test\n");
            break;

        case '1':
            x1_g = 100; y1_g = 240; x2_g = 540; y2_g = 240;
            drawMode = 1; lineWidth = 1.0;
            printf("Test 1: Horizontal line\n");
            break;

        case '2':
            x1_g = 320; y1_g = 100; x2_g = 320; y2_g = 380;
            drawMode = 1; lineWidth = 1.0;
            printf("Test 2: Vertical line\n");
            break;

        case '3':
            x1_g = 100; y1_g = 100; x2_g = 400; y2_g = 400;
            drawMode = 1; lineWidth = 1.0;
            printf("Test 3: Diagonal 45°\n");
            break;

        case '4':
            x1_g = 100; y1_g = 200; x2_g = 540; y2_g = 280;
            drawMode = 1; lineWidth = 1.0;
            printf("Test 4: Positive gentle slope (0 < m < 1)\n");
            break;

        case '5':
            x1_g = 500; y1_g = 100; x2_g = 400; y2_g = 380;
            drawMode = 1; lineWidth = 1.0;
            printf("Test 5: Negative steep slope (m < -1)\n");
            break;

        case '6':
            x1_g = 100; y1_g = 240; x2_g = 540; y2_g = 240;
            drawMode = 2; lineWidth = 15.0;
            printf("Test 6: Horizontal thick (4-way symmetry)\n");
            break;

        case '7':
            x1_g = 100; y1_g = 100; x2_g = 540; y2_g = 380;
            drawMode = 3; lineWidth = 20.0;
            printf("Test 7: Diagonal thick (8-way symmetry)\n");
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

// Special keys (arrow keys, function keys)
void specialKeys(int key, int x, int y) {
    switch(key) {
        case GLUT_KEY_UP:
            lineWidth += 1.0;
            if (lineWidth > 50.0) lineWidth = 50.0;
            printf("Width: %.1f (UP)\n", lineWidth);
            break;
        case GLUT_KEY_DOWN:
            lineWidth -= 1.0;
            if (lineWidth < 1.0) lineWidth = 1.0;
            printf("Width: %.1f (DOWN)\n", lineWidth);
            break;
        case GLUT_KEY_RIGHT:
            drawMode = (drawMode % 3) + 1;
            printf("Mode: %s (RIGHT)\n",
                   drawMode == 1 ? "Standard" :
                   drawMode == 2 ? "Thick 4-Way" : "Thick 8-Way");
            break;
        case GLUT_KEY_LEFT:
            drawMode = drawMode - 1;
            if (drawMode < 1) drawMode = 3;
            printf("Mode: %s (LEFT)\n",
                   drawMode == 1 ? "Standard" :
                   drawMode == 2 ? "Thick 4-Way" : "Thick 8-Way");
            break;
    }
    glutPostRedisplay();
}

// Initialize
void init() {
    glClearColor(0.0, 0.0, 0.0, 1.0);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, 640.0, 0.0, 480.0);
    glMatrixMode(GL_MODELVIEW);
}

int main(int argc, char** argv) {
    printf("=====================================================\n");
    printf("  Bresenham's Line Drawing Algorithm - Task 1 a & b\n");
    printf("=====================================================\n\n");

    printf("FEATURES:\n");
    printf("  a) Standard Bresenham (all slopes)\n");
    printf("  b) Thick lines with 4-way/8-way symmetry\n\n");

    printf("KEYBOARD CONTROLS:\n");
    printf("  'n' : Start new line input\n");
    printf("  't' : Toggle mode (Standard/4-Way/8-Way)\n");
    printf("  'w' : Increase width | 's' : Decrease width\n");
    printf("  '+/-' : Alternate width controls\n");
    printf("  'g' : Toggle grid\n");
    printf("  'c' : Clear screen\n");
    printf("  'i' : Toggle info display\n");
    printf("  '?' : Show test cases\n");
    printf("  '1-7' : Run quick tests\n");
    printf("  Arrow Keys: UP/DOWN (width), LEFT/RIGHT (mode)\n");
    printf("  'q' or ESC : Quit\n\n");

    printf("LINE ORIENTATIONS SUPPORTED:\n");
    printf("  - Horizontal (m = 0)\n");
    printf("  - Vertical (m = infinity)\n");
    printf("  - Diagonal (m = ±1)\n");
    printf("  - Positive slopes (all angles)\n");
    printf("  - Negative slopes (all angles)\n\n");

    printf("Press 'n' to start drawing or '?' for quick tests.\n\n");

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(640, 480);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Bresenham Line - Standard & Thick (Keyboard Only)");

    init();

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);

    glutMainLoop();
    return 0;
}
