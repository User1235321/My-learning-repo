#include <GL/freeglut.h>
#include <algorithm>
#include <cstdlib>

GLuint cubeTexture;

GLfloat lightPosition[] = {0.0f, -4.0f, 5.0f, 1.0f};
GLfloat lightColor[] = {1.0f, 1.0f, 1.0f};

float lightIntensity = 1.0f;
float transparency = 0.65f;

bool textureEnabled = true;

void createTexture()
{
  constexpr int size = 64;
  GLubyte pixels[size][size][3];

  for (int y = 0; y < size; ++y)
  {
    for (int x = 0; x < size; ++x)
    {
      bool dark = ((x / 8) + (y / 8)) % 2;

      pixels[y][x][0] = dark ? 60 : 220;
      pixels[y][x][1] = dark ? 60 : 220;
      pixels[y][x][2] = dark ? 60 : 220;
    }
  }

  glGenTextures(1, &cubeTexture);
  glBindTexture(GL_TEXTURE_2D, cubeTexture);

  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
}

void setMaterial(float r, float g, float b, float alpha, float specular, float shininess)
{
  GLfloat ambient[] = {r * 0.3f, g * 0.3f, b * 0.3f, alpha};
  GLfloat diffuse[] = {r, g, b, alpha};
  GLfloat reflection[] = {specular, specular, specular, alpha};

  glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, ambient);
  glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, diffuse);
  glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, reflection);
  glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, shininess);
}

void configureLight()
{
  GLfloat color[] = {lightColor[0] * lightIntensity, lightColor[1] * lightIntensity, lightColor[2] * lightIntensity,
                     1.0f};

  glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);
  glLightfv(GL_LIGHT0, GL_DIFFUSE, color);
  glLightfv(GL_LIGHT0, GL_SPECULAR, color);
}

void drawCubeFace(float angle, float x, float y, float z)
{
  glPushMatrix();

  glRotatef(angle, x, y, z);
  glTranslatef(0.0f, 0.0f, 1.0f);

  glBegin(GL_QUADS);

  glNormal3f(0.0f, 0.0f, 1.0f);

  glTexCoord2f(0.0f, 0.0f);
  glVertex3f(-1.0f, -1.0f, 0.0f);

  glTexCoord2f(1.0f, 0.0f);
  glVertex3f(1.0f, -1.0f, 0.0f);

  glTexCoord2f(1.0f, 1.0f);
  glVertex3f(1.0f, 1.0f, 0.0f);

  glTexCoord2f(0.0f, 1.0f);
  glVertex3f(-1.0f, 1.0f, 0.0f);

  glEnd();

  glPopMatrix();
}

void drawMatteCube()
{
  glPushMatrix();
  glTranslatef(-3.0f, 0.0f, 0.0f);

  setMaterial(0.9f, 0.9f, 0.9f, 1.0f, 0.0f, 0.0f);

  if (textureEnabled)
  {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, cubeTexture);
  }

  drawCubeFace(0.0f, 1.0f, 0.0f, 0.0f);
  drawCubeFace(180.0f, 1.0f, 0.0f, 0.0f);
  drawCubeFace(90.0f, 1.0f, 0.0f, 0.0f);
  drawCubeFace(-90.0f, 1.0f, 0.0f, 0.0f);
  drawCubeFace(90.0f, 0.0f, 1.0f, 0.0f);
  drawCubeFace(-90.0f, 0.0f, 1.0f, 0.0f);

  glDisable(GL_TEXTURE_2D);
  glPopMatrix();
}

void drawPolishedSphere()
{
  glPushMatrix();

  setMaterial(0.15f, 0.35f, 0.9f, 1.0f, 1.0f, 128.0f);
  glutSolidSphere(1.0, 64, 64);

  glPopMatrix();
}

void drawTransparentCylinder()
{
  glPushMatrix();
  glTranslatef(3.0f, 0.0f, -1.0f);

  setMaterial(0.1f, 0.8f, 0.5f, 1.0f - transparency, 0.4f, 32.0f);

  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  glDepthMask(GL_FALSE);
  glEnable(GL_CULL_FACE);

  glCullFace(GL_FRONT);
  glutSolidCylinder(0.9, 2.0, 48, 16);

  glCullFace(GL_BACK);
  glutSolidCylinder(0.9, 2.0, 48, 16);

  glDisable(GL_CULL_FACE);
  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);

  glPopMatrix();
}

void display()
{
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();

  gluLookAt(4.0, -13.0, 6.0, 0.0, 0.0, 0.0, 0.0, 0.0, 1.0);

  configureLight();

  drawMatteCube();
  drawPolishedSphere();
  drawTransparentCylinder();

  glutSwapBuffers();
}

void reshape(int width, int height)
{
  height = std::max(height, 1);

  glViewport(0, 0, width, height);

  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();

  gluPerspective(45.0, static_cast<double>(width) / height, 0.1, 100.0);

  glMatrixMode(GL_MODELVIEW);
}

void setLightColor(float r, float g, float b)
{
  lightColor[0] = r;
  lightColor[1] = g;
  lightColor[2] = b;
}

void keyboard(unsigned char key, int, int)
{
  switch (key)
  {
    case '1':
      setLightColor(1.0f, 1.0f, 1.0f);
      break;

    case '2':
      setLightColor(1.0f, 0.0f, 0.0f);
      break;

    case '3':
      setLightColor(0.0f, 1.0f, 0.0f);
      break;

    case '4':
      setLightColor(0.0f, 0.0f, 1.0f);
      break;

    case '+':
    case '=':
      lightIntensity += 0.1f;
      break;

    case '-':
      lightIntensity -= 0.1f;
      break;

    case 't':
    case 'T':
      textureEnabled = !textureEnabled;
      break;

    case 27:
      std::exit(0);
  }

  lightIntensity = std::clamp(lightIntensity, 0.0f, 2.0f);

  glutPostRedisplay();
}

void specialKeyboard(int key, int, int)
{
  constexpr float step = 0.5f;

  switch (key)
  {
    case GLUT_KEY_LEFT:
      lightPosition[0] -= step;
      break;

    case GLUT_KEY_RIGHT:
      lightPosition[0] += step;
      break;

    case GLUT_KEY_UP:
      lightPosition[2] += step;
      break;

    case GLUT_KEY_DOWN:
      lightPosition[2] -= step;
      break;

    case GLUT_KEY_PAGE_UP:
      lightPosition[1] += step;
      break;

    case GLUT_KEY_PAGE_DOWN:
      lightPosition[1] -= step;
      break;
  }

  glutPostRedisplay();
}

void initialize()
{
  glClearColor(0.08f, 0.08f, 0.08f, 1.0f);

  glEnable(GL_DEPTH_TEST);
  glEnable(GL_LIGHTING);
  glEnable(GL_LIGHT0);
  glEnable(GL_NORMALIZE);

  glShadeModel(GL_SMOOTH);

  glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);
  glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);

  createTexture();
}

int main(int argc, char ** argv)
{
  glutInit(&argc, argv);

  glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);

  glutInitWindowSize(1200, 800);
  glutCreateWindow("Lab 2 - Materials and Lighting");

  initialize();

  glutDisplayFunc(display);
  glutReshapeFunc(reshape);
  glutKeyboardFunc(keyboard);
  glutSpecialFunc(specialKeyboard);

  glutMainLoop();

  return 0;
}
