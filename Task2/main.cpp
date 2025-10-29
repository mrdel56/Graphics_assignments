#include <GL/glut.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

// Global variables
int centerX = 320;
int centerY = 240;
int numCircles = 10;      // CHANGED: Max circles reduced to 10
float startRadius = 5.0;   // CHANGED: Reduced starting radius from 20 to 5
float radiusIncrement = 15.0;
float startThickness = 1.0;
float thicknessIncrement = 1.5;
bool animate = false;
int currentCircle = 1;
bool showAll = false;

// Color structure
struct Color {
    float r, g, b;
};

// Function to interpolate between two colors
Color interpolateColor(Color c1, Color c2, float t) {
    Color result;
    result.r = c1.r + (c2.r - c1.r) * t;
    result.g = c1.g + (c2.g - c1.g) * t;
    result.b = c1.b + (c2.b - c1.b) * t;
    return result;
}

// Put pixel with color
void putPixel(int x, int y, Color color) {
    glColor3f(color.r, color.g, color.b);
    glBegin(GL_POINTS);
    glVertex2i(x, y);
    glEnd();
}

// Draw 8 symmetric points of circle
void drawCirclePoints(int xc, int yc, int x, int y, Color color) {
    putPixel(xc + x, yc + y, color);
    putPixel(xc - x, yc + y, color);
    putPixel(xc + x, yc - y, color);
    putPixel(xc - x, yc - y, color);
    putPixel(xc + y, yc + x, color);
    putPixel(xc - y, yc + x, color);
    putPixel(xc + y, yc - x, color);
    putPixel(xc - y, yc - x, color);
}

// Bresenham's circle drawing algorithm
void bresenhamCircle(int xc, int yc, int r, Color color) {
    int x = 0;
    int y = r;
    int d = 3 - 2 * r;

    drawCirclePoints(xc, yc, x, y, color);

    while (y >= x) {
        x++;

        if (d > 0) {
            y--;
            d = d + 4 * (x - y) + 10;
        } else {
            d = d + 4 * x + 6;
        }

        drawCirclePoints(xc, yc, x, y, color);
    }
}

// Draw thick circle by drawing multiple circles
void drawThickCircle(int xc, int yc, float radius, float thickness, Color color) {
    int halfThickness = (int)(thickness / 2.0);

    // Draw multiple circles to create thickness
    for (int i = -halfThickness; i <= halfThickness; i++) {
        int r = (int)(radius + i);
        if (r > 0) {
            bresenhamCircle(xc, yc, r, color);
        }
    }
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

    // Display instructions
    drawText("=== Task 2: Concentric Circles with Color Gradient ===", 10, 465);
    drawText("'d': All | 'a': Animate | 'n/b': Next/Back | 'c': Clear | 'x': Reset", 10, 445);

    char info[150];
    sprintf(info, "Total Circles: %d | Showing: %d | Start Radius: %.1f | Radius Inc: %.1f | Thickness Inc: %.1f",
            numCircles, currentCircle, startRadius, radiusIncrement, thicknessIncrement);
    drawText(info, 10, 425);

    // Define gradient colors (from inner to outer)
    Color innerColor = {1.0, 0.0, 0.0};  // Red
    Color outerColor = {0.0, 0.0, 1.0};  // Blue

    // Determine how many circles to draw
    int circlesToDraw = showAll ? numCircles : currentCircle;

    // Draw concentric circles with gradient
    for (int i = 0; i < circlesToDraw; i++) {
        // Calculate radius and thickness for this circle
        float radius = startRadius + i * radiusIncrement;
        float thickness = startThickness + i * thicknessIncrement;

        // Calculate color gradient (0.0 to 1.0)
        float t = (numCircles > 1) ? (float)i / (numCircles - 1) : 0.0;
        Color circleColor = interpolateColor(innerColor, outerColor, t);

        // Draw the thick circle
        drawThickCircle(centerX, centerY, radius, thickness, circleColor);
    }

    // Display color gradient bar
    int barWidth = 400;
    int barHeight = 20;
    int barX = 120;
    int barY = 400;

    glBegin(GL_QUADS);
    for (int i = 0; i < barWidth; i++) {
        float t = (float)i / barWidth;
        Color c = interpolateColor(innerColor, outerColor, t);
        glColor3f(c.r, c.g, c.b);
        glVertex2i(barX + i, barY);
        glVertex2i(barX + i + 1, barY);
        glVertex2i(barX + i + 1, barY + barHeight);
        glVertex2i(barX + i, barY + barHeight);
    }
    glEnd();

    drawText("Inner", barX - 35, barY + 5);
    drawText("Outer", barX + barWidth + 10, barY + 5);

    glFlush();
    glutSwapBuffers();
}

// Timer for animation
void timer(int value) {
    if (animate) {
        currentCircle++;
        if (currentCircle > numCircles) {
            currentCircle = numCircles;
            animate = false;
            showAll = true;
            printf("Animation complete - all %d circles drawn\n", numCircles);
        }
        glutPostRedisplay();
        glutTimerFunc(100, timer, 0);
    }
}

// Keyboard callback
void keyboard(unsigned char key, int x, int y) {
    switch(key) {
        case 'd':
        case 'D':
            // Draw all circles
            animate = false;
            currentCircle = numCircles;
            showAll = true;
            printf("Drawing all %d concentric circles\n", numCircles);
            break;

        case 'a':
        case 'A':
            // Start animation
            animate = true;
            currentCircle = 0;
            showAll = false;
            glutTimerFunc(100, timer, 0);
            printf("Animation started - building circles one by one\n");
            break;

        case '+':
        case '=':
            // Increase number of circles
            numCircles += 1;
            if (numCircles > 10) numCircles = 10;  // CHANGED: Max 10 circles
            printf("Number of circles: %d\n", numCircles);
            if (showAll) currentCircle = numCircles;
            break;

        case '-':
        case '_':
            // Decrease number of circles
            numCircles -= 1;
            if (numCircles < 1) numCircles = 1;
            printf("Number of circles: %d\n", numCircles);
            if (currentCircle > numCircles) currentCircle = numCircles;
            break;

        case 'r':
        case 'R':
            // Increase start radius
            startRadius += 2.0;
            if (startRadius > 20.0) startRadius = 20.0;
            printf("Start radius: %.1f\n", startRadius);
            break;

        case 'f':
        case 'F':
            // Decrease start radius
            startRadius -= 2.0;
            if (startRadius < 2.0) startRadius = 2.0;
            printf("Start radius: %.1f\n", startRadius);
            break;

        case 't':
        case 'T':
            // Increase radius increment
            radiusIncrement += 2.0;
            if (radiusIncrement > 30.0) radiusIncrement = 30.0;
            printf("Radius increment: %.1f\n", radiusIncrement);
            break;

        case 'g':
        case 'G':
            // Decrease radius increment
            radiusIncrement -= 2.0;
            if (radiusIncrement < 5.0) radiusIncrement = 5.0;
            printf("Radius increment: %.1f\n", radiusIncrement);
            break;

        case 'w':
        case 'W':
            // Increase thickness increment
            thicknessIncrement += 0.5;
            if (thicknessIncrement > 5.0) thicknessIncrement = 5.0;
            printf("Thickness increment: %.1f\n", thicknessIncrement);
            break;

        case 's':
        case 'S':
            // Decrease thickness increment
            thicknessIncrement -= 0.5;
            if (thicknessIncrement < 0.5) thicknessIncrement = 0.5;
            printf("Thickness increment: %.1f\n", thicknessIncrement);
            break;

        case 'c':
        case 'C':
            // CHANGED: Clear - removes all circles from display
            animate = false;
            currentCircle = 0;
            showAll = false;
            printf("Screen cleared - no circles visible\n");
            break;

        case 'x':
        case 'X':
            // CHANGED: Reset - back to initial state with 1 circle
            animate = false;
            currentCircle = 1;
            showAll = false;
            numCircles = 10;
            startRadius = 5.0;
            radiusIncrement = 15.0;
            startThickness = 1.0;
            thicknessIncrement = 1.5;
            printf("Reset to initial state - showing 1 circle\n");
            break;

        case 'n':
        case 'N':
            // Add one more circle
            if (!showAll && currentCircle < numCircles) {
                currentCircle++;
                printf("Showing %d circles\n", currentCircle);
            } else if (currentCircle >= numCircles) {
                printf("Already showing all %d circles\n", numCircles);
            }
            break;

        case 'b':
        case 'B':
            // Remove one circle
            if (currentCircle > 0) {
                currentCircle--;
                showAll = false;
                if (currentCircle == 0) {
                    printf("All circles cleared\n");
                } else {
                    printf("Showing %d circles\n", currentCircle);
                }
            }
            break;

        case '1':
            // Preset 1: Red to Blue (default)
            printf("Color Scheme: Red to Blue\n");
            break;

        case '2':
            // Preset 2: You can modify colors in code for different schemes
            printf("Color Scheme 2 (modify in code)\n");
            break;

        case '3':
            // Preset 3: You can modify colors in code for different schemes
            printf("Color Scheme 3 (modify in code)\n");
            break;

        case 'q':
        case 'Q':
        case 27: // ESC
            printf("Exiting...\n");
            exit(0);
            break;
    }

    glutPostRedisplay();
}

// Special keys
void specialKeys(int key, int x, int y) {
    switch(key) {
        case GLUT_KEY_UP:
            numCircles += 1;
            if (numCircles > 10) numCircles = 10;  // CHANGED: Max 10 circles
            printf("Total circles: %d (UP)\n", numCircles);
            if (showAll) currentCircle = numCircles;
            break;
        case GLUT_KEY_DOWN:
            numCircles -= 1;
            if (numCircles < 1) numCircles = 1;
            printf("Total circles: %d (DOWN)\n", numCircles);
            if (currentCircle > numCircles) currentCircle = numCircles;
            break;
        case GLUT_KEY_RIGHT:
            radiusIncrement += 1.0;
            if (radiusIncrement > 30.0) radiusIncrement = 30.0;
            printf("Radius increment: %.1f (RIGHT)\n", radiusIncrement);
            break;
        case GLUT_KEY_LEFT:
            radiusIncrement -= 1.0;
            if (radiusIncrement < 5.0) radiusIncrement = 5.0;
            printf("Radius increment: %.1f (LEFT)\n", radiusIncrement);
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
    printf("  Task 2: Concentric Circles with Color Gradient\n");
    printf("=====================================================\n\n");

    printf("FEATURES:\n");
    printf("  - Multiple concentric circles using Bresenham algorithm\n");
    printf("  - Increasing radius and thickness\n");
    printf("  - Smooth color gradient from inner to outer\n");
    printf("  - Starts with ONE small circle (radius 5)\n");
    printf("  - Maximum 10 concentric circles\n\n");

    printf("KEYBOARD CONTROLS:\n");
    printf("  'd' : Draw all circles immediately\n");
    printf("  'a' : Animate circles (draw one by one)\n");
    printf("  'n' : Add next circle manually\n");
    printf("  'b' : Remove one circle (back)\n");
    printf("  'c' : Clear screen (remove all circles)\n");
    printf("  'x' : Reset to initial state (1 circle)\n");
    printf("  '+/-' : Increase/Decrease total number of circles (max 10)\n");
    printf("  'r/f' : Increase/Decrease start radius\n");
    printf("  't/g' : Increase/Decrease radius increment\n");
    printf("  'w/s' : Increase/Decrease thickness increment\n");
    printf("  '1-3' : Change color scheme\n");
    printf("  Arrow Keys: UP/DOWN (circles), LEFT/RIGHT (radius)\n");
    printf("  'q' or ESC : Quit\n\n");

    printf("Starting with 1 circle (radius 5).\n");
    printf("Press 'n' to add more, 'd' for all, 'a' to animate, 'c' to clear, 'x' to reset.\n\n");

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(640, 480);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Task 2 - Concentric Circles with Gradient");

    init();

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);

    glutMainLoop();
    return 0;
}
