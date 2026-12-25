#include <GL/freeglut.h>
#include <cstdlib>

int currentTask = 1;

void drawCubeAndSphere(float scale)
{
  glColor3f(1.0f, 1.0f, 1.0f);
  glutWireCube(2.0);

  glPushMatrix();

  glColor3f(0.2f, 0.8f, 1.0f);
  glScalef(scale, scale, scale);
  glutWireSphere(1.0, 24, 16);

  glPopMatrix();
}

void drawCylinders(bool transformed)
{
  glPushMatrix();

  if (transformed)
    glTranslatef(-2.5f, 0.0f, 0.0f);

  glTranslatef(0.0f, 0.0f, -1.0f);
  glColor3f(0.2f, 0.8f, 1.0f);
  glutWireCylinder(1.0, 2.0, 32, 8);

  glPopMatrix();

  glPushMatrix();

  glTranslatef(0.0f, 0.0f, 1.0f);

  if (transformed)
    glRotatef(45.0f, 0.0f, 1.0f, 0.0f);

  glColor3f(1.0f, 0.6f, 0.2f);
  glutWireCylinder(0.5, 1.5, 32, 8);

  glPopMatrix();
}

void display()
{
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();

  gluLookAt(7.0, -9.0, 6.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0);

  switch (currentTask)
  {
    case 1:
      drawCubeAndSphere(1.0f);
      break;

    case 2:
      drawCubeAndSphere(2.5f);
      break;

    case 3:
      drawCylinders(false);
      break;

    case 4:
      drawCylinders(true);
      break;
  }

  glutSwapBuffers();
}

void reshape(int width, int height)
{
  if (height == 0)
    height = 1;

  glViewport(0, 0, width, height);

  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();

  gluPerspective(45.0, static_cast<double>(width) / height, 0.1, 100.0);

  glMatrixMode(GL_MODELVIEW);
}

void keyboard(unsigned char key, int, int)
{
  switch (key)
  {
    case '1':
      currentTask = 1;
      glutSetWindowTitle("Task 1 - Cube and sphere");
      break;

    case '2':
      currentTask = 2;
      glutSetWindowTitle("Task 2 - Scaled sphere");
      break;

    case '3':
      currentTask = 3;
      glutSetWindowTitle("Task 3 - Cylinders");
      break;

    case '4':
      currentTask = 4;
      glutSetWindowTitle("Task 4 - Transformed cylinders");
      break;

    case 27:
      std::exit(0);
  }

  glutPostRedisplay();
}

int main(int argc, char ** argv)
{
  glutInit(&argc, argv);

  glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);

  glutInitWindowSize(1000, 800);
  glutCreateWindow("Task 1 - Cube and sphere");

  glClearColor(0.08f, 0.08f, 0.08f, 1.0f);
  glEnable(GL_DEPTH_TEST);
  glLineWidth(1.5f);

  glutDisplayFunc(display);
  glutReshapeFunc(reshape);
  glutKeyboardFunc(keyboard);

  glutMainLoop();

  return 0;
}
