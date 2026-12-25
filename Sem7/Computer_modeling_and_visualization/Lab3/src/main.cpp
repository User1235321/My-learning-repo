#include <GL/glew.h>

#if !defined(GLEW_VERSION_3_3)
#error "GLEW headers with OpenGL 3.3 support are required"
#endif

#include <GL/freeglut.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <stdexcept>

constexpr int shadowSize = 2048;
int windowWidth = 1200;
int windowHeight = 800;
GLuint depthProgram, sceneProgram, depthFbo, depthTexture, cubeTexture;

glm::vec3 lightPosition(-3.0f, -4.0f, 7.0f);
glm::vec3 lightColor(1.0f);
const glm::vec3 cameraPosition(4.0f, -13.0f, 7.0f);
float lightIntensity = 1.0f;
float lightAngle = 0.0f;
bool animateLight = false;
bool textureEnabled = true;

const char * depthVertex = R"GLSL(
#version 120
uniform mat4 lightSpaceMatrix;

void main()
{
    gl_Position = lightSpaceMatrix * gl_ModelViewMatrix * gl_Vertex;
}
)GLSL";

const char * depthFragment = R"GLSL(
#version 120
void main()
{
}
)GLSL";

const char * sceneVertex = R"GLSL(
#version 120
uniform mat4 cameraMatrix;
uniform mat4 lightSpaceMatrix;
varying vec3 worldPosition;
varying vec3 worldNormal;
varying vec2 texCoords;
varying vec4 lightSpacePosition;

void main()
{
    vec4 world = gl_ModelViewMatrix * gl_Vertex;
    worldPosition = world.xyz;
    worldNormal = gl_NormalMatrix * gl_Normal;
    texCoords = gl_MultiTexCoord0.xy;
    lightSpacePosition = lightSpaceMatrix * world;
    gl_Position = cameraMatrix * world;
}
)GLSL";

const char * sceneFragment = R"GLSL(
#version 120
uniform sampler2D shadowMap;
uniform sampler2D colorTexture;
uniform vec3 lightPosition;
uniform vec3 lightColor;
uniform vec3 cameraPosition;
uniform float lightIntensity;
uniform float shadowTexelSize;
uniform vec3 materialColor;
uniform float materialAlpha;
uniform float materialSpecular;
uniform float materialShininess;
uniform bool useTexture;

varying vec3 worldPosition;
varying vec3 worldNormal;
varying vec2 texCoords;
varying vec4 lightSpacePosition;

float calculateShadow(vec3 normal, vec3 lightDirection)
{
    if (lightSpacePosition.w <= 0.0)
        return 0.0;

    vec3 projected = lightSpacePosition.xyz / lightSpacePosition.w;
    projected = projected * 0.5 + 0.5;

    if (projected.x < 0.0 || projected.x > 1.0 ||
        projected.y < 0.0 || projected.y > 1.0 ||
        projected.z < 0.0 || projected.z > 1.0)
        return 0.0;

    float bias = max(0.0007 * (1.0 - dot(normal, lightDirection)), 0.00015);
    float shadow = 0.0;

    for (int x = -1; x <= 1; ++x)
    {
        for (int y = -1; y <= 1; ++y)
        {
            vec2 offset = vec2(float(x), float(y)) * shadowTexelSize;
            float depth = texture2D(shadowMap, projected.xy + offset).r;
            shadow += projected.z - bias > depth ? 1.0 : 0.0;
        }
    }

    return shadow / 9.0;
}

void main()
{
    vec3 base = materialColor;

    if (useTexture)
        base *= texture2D(colorTexture, texCoords).rgb;

    vec3 normal = normalize(worldNormal);
    if (!gl_FrontFacing)
        normal = -normal;

    vec3 lightDirection = normalize(lightPosition - worldPosition);
    vec3 viewDirection = normalize(cameraPosition - worldPosition);
    vec3 reflected = reflect(-lightDirection, normal);

    float diffuse = max(dot(normal, lightDirection), 0.0);
    float specular = 0.0;

    if (diffuse > 0.0 && materialSpecular > 0.0)
        specular = materialSpecular * pow(max(dot(viewDirection, reflected), 0.0), materialShininess);

    float shadow = calculateShadow(normal, lightDirection);
    vec3 ambient = base * 0.22;
    vec3 direct = (base * diffuse + vec3(specular)) * lightColor * lightIntensity;
    vec3 result = ambient + (1.0 - shadow) * direct;

    gl_FragColor = vec4(result, materialAlpha);
}
)GLSL";

GLuint compileShader(GLenum type, const char * source)
{
  GLuint shader = glCreateShader(type);
  glShaderSource(shader, 1, &source, nullptr);
  glCompileShader(shader);

  GLint success;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
  if (!success)
  {
    char log[4096] = {};
    glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
    throw std::runtime_error(log);
  }

  return shader;
}

GLuint createProgram(const char * vertexSource, const char * fragmentSource)
{
  GLuint vertex = compileShader(GL_VERTEX_SHADER, vertexSource);
  GLuint fragment = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
  GLuint program = glCreateProgram();

  glAttachShader(program, vertex);
  glAttachShader(program, fragment);
  glLinkProgram(program);

  GLint success;
  glGetProgramiv(program, GL_LINK_STATUS, &success);
  if (!success)
  {
    char log[4096] = {};
    glGetProgramInfoLog(program, sizeof(log), nullptr, log);
    throw std::runtime_error(log);
  }

  glDeleteShader(vertex);
  glDeleteShader(fragment);
  return program;
}

void setMatrix(GLuint program, const char * name, const glm::mat4 & matrix)
{
  glUniformMatrix4fv(glGetUniformLocation(program, name), 1, GL_FALSE, glm::value_ptr(matrix));
}

void setVector(GLuint program, const char * name, const glm::vec3 & value)
{
  glUniform3fv(glGetUniformLocation(program, name), 1, glm::value_ptr(value));
}

void setFloat(GLuint program, const char * name, float value)
{
  glUniform1f(glGetUniformLocation(program, name), value);
}

void setInt(GLuint program, const char * name, int value)
{
  glUniform1i(glGetUniformLocation(program, name), value);
}

void createShadowMap()
{
  glGenTextures(1, &depthTexture);
  glBindTexture(GL_TEXTURE_2D, depthTexture);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, shadowSize, shadowSize, 0, GL_DEPTH_COMPONENT, GL_FLOAT,
               nullptr);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_NONE);

  const GLfloat border[] = {1.0f, 1.0f, 1.0f, 1.0f};
  glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

  glGenFramebuffers(1, &depthFbo);
  glBindFramebuffer(GL_FRAMEBUFFER, depthFbo);
  glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthTexture, 0);
  glDrawBuffer(GL_NONE);
  glReadBuffer(GL_NONE);

  if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    throw std::runtime_error("Shadow framebuffer is incomplete");

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glBindTexture(GL_TEXTURE_2D, 0);
}

void createCubeTexture()
{
  constexpr int size = 64;
  GLubyte pixels[size][size][3];

  for (int y = 0; y < size; ++y)
  {
    for (int x = 0; x < size; ++x)
    {
      GLubyte color = ((x / 8 + y / 8) % 2) ? 60 : 220;
      pixels[y][x][0] = color;
      pixels[y][x][1] = color;
      pixels[y][x][2] = color;
    }
  }

  glGenTextures(1, &cubeTexture);
  glBindTexture(GL_TEXTURE_2D, cubeTexture);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels);
  glBindTexture(GL_TEXTURE_2D, 0);
}

void setMaterial(const glm::vec3 & color, float alpha, float specular, float shininess, bool textured = false)
{
  setVector(sceneProgram, "materialColor", color);
  setFloat(sceneProgram, "materialAlpha", alpha);
  setFloat(sceneProgram, "materialSpecular", specular);
  setFloat(sceneProgram, "materialShininess", shininess);
  setInt(sceneProgram, "useTexture", textured);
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

void drawCube(bool depthPass)
{
  if (!depthPass)
    setMaterial(glm::vec3(0.9f), 1.0f, 0.0f, 0.0f, textureEnabled);

  glPushMatrix();
  glTranslatef(-3.0f, 0.0f, 0.0f);
  drawCubeFace(0.0f, 1.0f, 0.0f, 0.0f);
  drawCubeFace(180.0f, 1.0f, 0.0f, 0.0f);
  drawCubeFace(90.0f, 1.0f, 0.0f, 0.0f);
  drawCubeFace(-90.0f, 1.0f, 0.0f, 0.0f);
  drawCubeFace(90.0f, 0.0f, 1.0f, 0.0f);
  drawCubeFace(-90.0f, 0.0f, 1.0f, 0.0f);
  glPopMatrix();
}

void drawSphere(bool depthPass)
{
  if (!depthPass)
    setMaterial(glm::vec3(0.15f, 0.35f, 0.9f), 1.0f, 1.0f, 128.0f);

  glPushMatrix();
  glTranslatef(0.0f, 0.0f, 0.0f);
  glutSolidSphere(1.0, 64, 64);
  glPopMatrix();
}

void drawCylinder(bool depthPass)
{
  glPushMatrix();
  glTranslatef(3.0f, 0.0f, -1.0f);

  if (depthPass)
  {
    glutSolidCylinder(0.9, 2.0, 48, 16);
  }
  else
  {
    setMaterial(glm::vec3(0.1f, 0.8f, 0.5f), 0.35f, 0.4f, 32.0f);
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
  }

  glPopMatrix();
}

void drawPlane()
{
  setMaterial(glm::vec3(0.67f, 0.68f, 0.70f), 1.0f, 0.0f, 0.0f);

  glBegin(GL_QUADS);
  glNormal3f(0.0f, 0.0f, 1.0f);
  glVertex3f(-7.0f, -5.0f, -1.0f);
  glVertex3f(7.0f, -5.0f, -1.0f);
  glVertex3f(7.0f, 5.0f, -1.0f);
  glVertex3f(-7.0f, 5.0f, -1.0f);
  glEnd();
}

glm::mat4 getLightMatrix()
{
  glm::mat4 projection = glm::perspective(glm::radians(110.0f), 1.0f, 0.5f, 35.0f);
  glm::mat4 view = glm::lookAt(lightPosition, glm::vec3(0.0f, 0.0f, -1.0f), glm::vec3(0.0f, 1.0f, 0.0f));
  return projection * view;
}

glm::mat4 getCameraMatrix()
{
  float aspect = static_cast<float>(windowWidth) / windowHeight;
  glm::mat4 projection = glm::perspective(glm::radians(50.0f), aspect, 0.1f, 100.0f);
  glm::mat4 view = glm::lookAt(cameraPosition, glm::vec3(0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
  return projection * view;
}

void renderDepthPass(const glm::mat4 & lightMatrix)
{
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, 0);
  glViewport(0, 0, shadowSize, shadowSize);
  glBindFramebuffer(GL_FRAMEBUFFER, depthFbo);
  glClear(GL_DEPTH_BUFFER_BIT);
  glUseProgram(depthProgram);
  setMatrix(depthProgram, "lightSpaceMatrix", lightMatrix);
  glLoadIdentity();

  drawCube(true);
  drawSphere(true);
  drawCylinder(true);

  glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void renderScenePass(const glm::mat4 & lightMatrix)
{
  glViewport(0, 0, windowWidth, windowHeight);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  glUseProgram(sceneProgram);

  setMatrix(sceneProgram, "lightSpaceMatrix", lightMatrix);
  setMatrix(sceneProgram, "cameraMatrix", getCameraMatrix());
  setVector(sceneProgram, "lightPosition", lightPosition);
  setVector(sceneProgram, "lightColor", lightColor);
  setVector(sceneProgram, "cameraPosition", cameraPosition);
  setFloat(sceneProgram, "lightIntensity", lightIntensity);
  setFloat(sceneProgram, "shadowTexelSize", 1.0f / shadowSize);

  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, depthTexture);
  setInt(sceneProgram, "shadowMap", 0);
  glActiveTexture(GL_TEXTURE1);
  glBindTexture(GL_TEXTURE_2D, cubeTexture);
  setInt(sceneProgram, "colorTexture", 1);
  glActiveTexture(GL_TEXTURE0);

  glLoadIdentity();
  drawPlane();
  drawCube(false);
  drawSphere(false);
  drawCylinder(false);

  glUseProgram(0);
}

void display()
{
  glm::mat4 lightMatrix = getLightMatrix();
  renderDepthPass(lightMatrix);
  renderScenePass(lightMatrix);
  glutSwapBuffers();
}

void reshape(int width, int height)
{
  windowWidth = std::max(width, 1);
  windowHeight = std::max(height, 1);
  glutPostRedisplay();
}

void keyboard(unsigned char key, int, int)
{
  switch (key)
  {
    case '1':
      lightColor = glm::vec3(1.0f);
      break;
    case '2':
      lightColor = glm::vec3(1.0f, 0.0f, 0.0f);
      break;
    case '3':
      lightColor = glm::vec3(0.0f, 1.0f, 0.0f);
      break;
    case '4':
      lightColor = glm::vec3(0.0f, 0.0f, 1.0f);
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
    case 'a':
    case 'A':
      animateLight = !animateLight;
      lightAngle = std::atan2(lightPosition.y, lightPosition.x);
      break;
    case 'r':
    case 'R':
      animateLight = false;
      lightPosition = glm::vec3(-3.0f, -4.0f, 7.0f);
      lightColor = glm::vec3(1.0f);
      lightIntensity = 1.0f;
      textureEnabled = true;
      break;
    case 27:
      glutLeaveMainLoop();
      break;
  }

  lightIntensity = std::clamp(lightIntensity, 0.0f, 2.0f);
  glutPostRedisplay();
}

void specialKeyboard(int key, int, int)
{
  constexpr float step = 0.5f;
  animateLight = false;

  switch (key)
  {
    case GLUT_KEY_LEFT:
      lightPosition.x -= step;
      break;
    case GLUT_KEY_RIGHT:
      lightPosition.x += step;
      break;
    case GLUT_KEY_PAGE_UP:
      lightPosition.y += step;
      break;
    case GLUT_KEY_PAGE_DOWN:
      lightPosition.y -= step;
      break;
    case GLUT_KEY_UP:
      lightPosition.z += step;
      break;
    case GLUT_KEY_DOWN:
      lightPosition.z -= step;
      break;
  }

  lightPosition.x = std::clamp(lightPosition.x, -6.0f, 6.0f);
  lightPosition.y = std::clamp(lightPosition.y, -6.0f, 6.0f);
  lightPosition.z = std::clamp(lightPosition.z, 4.0f, 12.0f);
  glutPostRedisplay();
}

void timer(int)
{
  if (animateLight)
  {
    lightAngle += 0.018f;
    lightPosition.x = 5.0f * std::cos(lightAngle);
    lightPosition.y = 5.0f * std::sin(lightAngle);
    glutPostRedisplay();
  }

  glutTimerFunc(16, timer, 0);
}

void initialize()
{
  glewExperimental = GL_TRUE;
  if (glewInit() != GLEW_OK)
    throw std::runtime_error("Failed to initialize GLEW");

  if (!GLEW_VERSION_3_3)
    throw std::runtime_error("OpenGL 3.3 compatibility context is required");

  glClearColor(0.08f, 0.08f, 0.08f, 1.0f);
  glEnable(GL_DEPTH_TEST);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();

  depthProgram = createProgram(depthVertex, depthFragment);
  sceneProgram = createProgram(sceneVertex, sceneFragment);
  createShadowMap();
  createCubeTexture();
}

int main(int argc, char ** argv)
{
  glutInit(&argc, argv);
  glutInitContextVersion(3, 3);
  glutInitContextProfile(GLUT_COMPATIBILITY_PROFILE);
  glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
  glutInitWindowSize(windowWidth, windowHeight);
  glutCreateWindow("Lab 3 - Shadow Mapping");

  try
  {
    initialize();
  }
  catch (const std::exception & error)
  {
    std::cerr << error.what() << '\n';
    return EXIT_FAILURE;
  }

  glutDisplayFunc(display);
  glutReshapeFunc(reshape);
  glutKeyboardFunc(keyboard);
  glutSpecialFunc(specialKeyboard);
  glutTimerFunc(16, timer, 0);
  glutMainLoop();

  return EXIT_SUCCESS;
}
