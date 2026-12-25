#include <GL/freeglut.h>
#include <GL/glu.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <limits>
#include <random>
#include <sstream>
#include <string>

using glm::vec3;

constexpr int particleCount = 800;
constexpr int trailLength = 10;
constexpr int trailInterval = 5;
constexpr float timeStep = 1.0f / 120.0f;
constexpr float emitterX = -4.5f;
constexpr float emitterHalfSize = 2.4f;
constexpr float cubeHalfSize = 1.5f;
constexpr float initialSpeed = 2.4f;
constexpr float speedFactor = 0.32f;
constexpr float epsilon = 0.0001f;
constexpr float cameraRotationSpeed = 75.0f;
constexpr float cameraResponse = 16.0f;

const vec3 cubeCenter(0.0f, 0.0f, 0.0f);
const vec3 emitterNormal(1.0f, 0.0f, 0.0f);
const vec3 initialColor(0.15f, 0.75f, 1.0f);
const vec3 collisionColor(1.0f, 0.48f, 0.08f);
const glm::mat4 cubeRotation =
    glm::rotate(glm::rotate(glm::mat4(1.0f), glm::radians(27.0f), vec3(0, 0, 1)), glm::radians(14.0f), vec3(0, 1, 0));
const glm::mat3 cubeAxes(cubeRotation);
const glm::mat3 inverseCubeAxes = glm::transpose(cubeAxes);

struct Particle
{
    vec3 position;
    vec3 velocity;
    vec3 color;
    float size;
    float age;
    float lifetime;
    bool hasTrail;
    std::array<vec3, trailLength> trail;
    int trailHead;
    int trailCount;
    int trailTicks;
};

struct Collision
{
    float fraction;
    vec3 normal;
};

std::array<Particle, particleCount> particles;
std::mt19937 generator(std::random_device{}());

int windowWidth = 1200;
int windowHeight = 800;
int lastTime = 0;
float accumulator = 0.0f;
float cameraYaw = -70.0f;
float cameraPitch = 24.0f;
float cameraDistance = 22.0f;
glm::vec2 cameraAngularVelocity(0.0f);
std::array<bool, 4> cameraKeys{};
unsigned long long collisionCount = 0;
bool paused = false;
bool trailsVisible = true;

float randomFloat(float min, float max)
{
  return std::uniform_real_distribution<float>(min, max)(generator);
}

float emitterDistance(const vec3 & position)
{
  const vec3 nearestPoint(emitterX, std::max(-emitterHalfSize, std::min(emitterHalfSize, position.y)),
                          std::max(-emitterHalfSize, std::min(emitterHalfSize, position.z)));

  return glm::length(position - nearestPoint);
}

float particleSpeed(const vec3 & position)
{
  return initialSpeed + speedFactor * emitterDistance(position);
}

void addTrailPoint(Particle & particle)
{
  particle.trail[particle.trailHead] = particle.position;
  particle.trailHead = (particle.trailHead + 1) % trailLength;
  particle.trailCount = std::min(particle.trailCount + 1, trailLength);
}

void spawnParticle(Particle & particle)
{
  particle.position =
      vec3(emitterX, randomFloat(-emitterHalfSize, emitterHalfSize), randomFloat(-emitterHalfSize, emitterHalfSize));
  particle.velocity = emitterNormal * initialSpeed;
  particle.color = initialColor;
  particle.size = randomFloat(2.5f, 4.5f);
  particle.age = 0.0f;
  particle.lifetime = randomFloat(3.0f, 3.5f);
  particle.hasTrail = true;
  particle.trailHead = 0;
  particle.trailCount = 0;
  particle.trailTicks = 0;
  addTrailPoint(particle);
}

bool intersectCube(const vec3 & start, const vec3 & displacement, Collision & hit)
{
  const vec3 origin = inverseCubeAxes * (start - cubeCenter);
  const vec3 delta = inverseCubeAxes * displacement;

  float enter = -std::numeric_limits<float>::infinity();
  float leave = std::numeric_limits<float>::infinity();
  vec3 localNormal(0.0f);

  for (int axis = 0; axis < 3; ++axis)
  {
    if (std::abs(delta[axis]) < 1e-8f)
    {
      if (std::abs(origin[axis]) > cubeHalfSize)
        return false;
      continue;
    }

    float nearTime = (-cubeHalfSize - origin[axis]) / delta[axis];
    float farTime = (cubeHalfSize - origin[axis]) / delta[axis];
    float normalSign = -1.0f;

    if (nearTime > farTime)
    {
      std::swap(nearTime, farTime);
      normalSign = 1.0f;
    }

    if (nearTime > enter)
    {
      enter = nearTime;
      localNormal = vec3(0.0f);
      localNormal[axis] = normalSign;
    }

    leave = std::min(leave, farTime);
    if (enter > leave)
      return false;
  }

  if (enter < 0.0f || enter > 1.0f || leave < 0.0f)
    return false;

  hit.fraction = enter;
  hit.normal = cubeAxes * localNormal;
  return glm::dot(displacement, hit.normal) < 0.0f;
}

void updateVelocity(Particle & particle)
{
  particle.velocity = glm::normalize(particle.velocity) * particleSpeed(particle.position);
}

void advanceParticle(Particle & particle, float dt)
{
  updateVelocity(particle);
  const vec3 displacement = particle.velocity * dt;
  Collision hit{};

  if (intersectCube(particle.position, displacement, hit))
  {
    particle.position += displacement * hit.fraction;
    addTrailPoint(particle);
    particle.velocity = glm::reflect(particle.velocity, hit.normal);
    particle.position += hit.normal * epsilon;
    updateVelocity(particle);
    particle.position += particle.velocity * dt * (1.0f - hit.fraction);
    particle.color = collisionColor;
    ++collisionCount;
  }
  else
  {
    particle.position += displacement;
  }

  updateVelocity(particle);
}

void updateParticle(Particle & particle, float dt)
{
  particle.age += dt;
  if (particle.age >= particle.lifetime)
  {
    spawnParticle(particle);
    return;
  }

  advanceParticle(particle, dt);

  if (++particle.trailTicks >= trailInterval)
  {
    addTrailPoint(particle);
    particle.trailTicks = 0;
  }
}

void resetSimulation()
{
  for (auto & particle : particles)
  {
    spawnParticle(particle);
    const int steps = static_cast<int>(randomFloat(0.0f, particle.lifetime) / timeStep);
    for (int step = 0; step < steps; ++step)
      updateParticle(particle, timeStep);
  }
  collisionCount = 0;
  accumulator = 0.0f;
  lastTime = glutGet(GLUT_ELAPSED_TIME);
}

void drawEmitter()
{
  glEnable(GL_BLEND);
  glDepthMask(GL_FALSE);
  glColor4f(0.1f, 0.55f, 0.8f, 0.12f);
  glBegin(GL_QUADS);
  glVertex3f(emitterX, -emitterHalfSize, -emitterHalfSize);
  glVertex3f(emitterX, emitterHalfSize, -emitterHalfSize);
  glVertex3f(emitterX, emitterHalfSize, emitterHalfSize);
  glVertex3f(emitterX, -emitterHalfSize, emitterHalfSize);
  glEnd();
  glDepthMask(GL_TRUE);

  glColor4f(0.2f, 0.7f, 0.9f, 0.45f);
  glLineWidth(1.0f);
  glBegin(GL_LINES);
  constexpr int divisions = 12;
  for (int i = 0; i <= divisions; ++i)
  {
    const float p = -emitterHalfSize + 2.0f * emitterHalfSize * i / divisions;
    glVertex3f(emitterX, p, -emitterHalfSize);
    glVertex3f(emitterX, p, emitterHalfSize);
    glVertex3f(emitterX, -emitterHalfSize, p);
    glVertex3f(emitterX, emitterHalfSize, p);
  }
  glEnd();

  glColor3f(0.35f, 0.85f, 1.0f);
  glLineWidth(2.0f);
  glBegin(GL_LINE_LOOP);
  glVertex3f(emitterX, -emitterHalfSize, -emitterHalfSize);
  glVertex3f(emitterX, emitterHalfSize, -emitterHalfSize);
  glVertex3f(emitterX, emitterHalfSize, emitterHalfSize);
  glVertex3f(emitterX, -emitterHalfSize, emitterHalfSize);
  glEnd();
  glDisable(GL_BLEND);
}

void drawCollider()
{
  glPushMatrix();
  glTranslatef(cubeCenter.x, cubeCenter.y, cubeCenter.z);
  glMultMatrixf(glm::value_ptr(cubeRotation));

  glEnable(GL_LIGHTING);
  glEnable(GL_POLYGON_OFFSET_FILL);
  glPolygonOffset(1.0f, 1.0f);
  glColor3f(0.42f, 0.46f, 0.53f);
  glutSolidCube(2.0f * cubeHalfSize);
  glDisable(GL_POLYGON_OFFSET_FILL);
  glDisable(GL_LIGHTING);

  glColor3f(0.78f, 0.83f, 0.9f);
  glLineWidth(1.5f);
  glutWireCube(2.0f * cubeHalfSize);
  glPopMatrix();
}

float particleOpacity(const Particle & particle)
{
  const float remaining = 1.0f - particle.age / particle.lifetime;
  return std::min(1.0f, remaining * 4.0f);
}

void drawTrail(const Particle & particle)
{
  if (!particle.hasTrail || particle.trailCount < 1)
    return;

  glBegin(GL_LINE_STRIP);
  for (int i = 0; i < particle.trailCount; ++i)
  {
    const int index = (particle.trailHead - particle.trailCount + i + trailLength) % trailLength;
    const float alpha = 0.65f * particleOpacity(particle) * (i + 1.0f) / particle.trailCount;
    glColor4f(particle.color.r, particle.color.g, particle.color.b, alpha);
    glVertex3fv(glm::value_ptr(particle.trail[index]));
  }
  glVertex3fv(glm::value_ptr(particle.position));
  glEnd();
}

void drawParticles()
{
  glEnable(GL_BLEND);
  glDepthMask(GL_FALSE);
  glLineWidth(1.0f);

  if (trailsVisible)
    for (const auto & particle : particles)
      drawTrail(particle);

  glEnable(GL_POINT_SMOOTH);
  for (const auto & particle : particles)
  {
    glPointSize(particle.size);
    glColor4f(particle.color.r, particle.color.g, particle.color.b, particleOpacity(particle));
    glBegin(GL_POINTS);
    glVertex3fv(glm::value_ptr(particle.position));
    glEnd();
  }
  glDisable(GL_POINT_SMOOTH);
  glDepthMask(GL_TRUE);
  glDisable(GL_BLEND);
}

void drawText(int x, int y, const std::string & text)
{
  glRasterPos2i(x, y);
  for (unsigned char c : text)
    glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, c);
}

void drawHud()
{
  glDisable(GL_DEPTH_TEST);
  glMatrixMode(GL_PROJECTION);
  glPushMatrix();
  glLoadIdentity();
  gluOrtho2D(0, windowWidth, 0, windowHeight);
  glMatrixMode(GL_MODELVIEW);
  glPushMatrix();
  glLoadIdentity();

  std::ostringstream info;
  info << "Variant 60 | Particles: " << particles.size() << " | Collisions: " << collisionCount
       << (paused ? " | PAUSED" : " | RUNNING");
  glColor3f(0.92f, 0.94f, 0.98f);
  drawText(18, windowHeight - 24, info.str());
  drawText(18, windowHeight - 44, "Speed = 2.4 + 0.32 * distance to emitter");
  drawText(18, windowHeight - 64, "Space: pause | R: reset | T: trails | Arrows: camera | +/-: zoom | Esc: exit");
  glColor3fv(glm::value_ptr(initialColor));
  drawText(18, 38, "Blue: emitted particles");
  glColor3fv(glm::value_ptr(collisionColor));
  drawText(18, 18, "Orange: reflected particles");

  glPopMatrix();
  glMatrixMode(GL_PROJECTION);
  glPopMatrix();
  glMatrixMode(GL_MODELVIEW);
  glEnable(GL_DEPTH_TEST);
}

void configureCamera()
{
  const float yaw = glm::radians(cameraYaw);
  const float pitch = glm::radians(cameraPitch);
  const vec3 target(1.0f, 0.0f, 0.0f);
  const vec3 eye =
      target + cameraDistance * vec3(std::cos(pitch) * std::cos(yaw), std::cos(pitch) * std::sin(yaw), std::sin(pitch));

  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  gluPerspective(45.0, static_cast<double>(windowWidth) / windowHeight, 0.1, 150.0);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  gluLookAt(eye.x, eye.y, eye.z, target.x, target.y, target.z, 0, 0, 1);
}

void display()
{
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
  configureCamera();

  const GLfloat lightPosition[] = {-4.0f, -6.0f, 9.0f, 1.0f};
  glLightfv(GL_LIGHT0, GL_POSITION, lightPosition);

  drawCollider();
  drawEmitter();
  drawParticles();
  drawHud();
  glutSwapBuffers();
}

void reshape(int width, int height)
{
  windowWidth = std::max(1, width);
  windowHeight = std::max(1, height);
  glViewport(0, 0, windowWidth, windowHeight);
  glutPostRedisplay();
}

void keyboard(unsigned char key, int, int)
{
  switch (key)
  {
    case ' ':
      paused = !paused;
      accumulator = 0.0f;
      lastTime = glutGet(GLUT_ELAPSED_TIME);
      break;
    case 'r':
    case 'R':
      resetSimulation();
      break;
    case 't':
    case 'T':
      trailsVisible = !trailsVisible;
      break;
    case '+':
    case '=':
      cameraDistance = std::max(7.0f, cameraDistance - 1.0f);
      break;
    case '-':
      cameraDistance = std::min(50.0f, cameraDistance + 1.0f);
      break;
    case 27:
      std::exit(0);
  }
  glutPostRedisplay();
}

void setCameraKey(int key, bool pressed)
{
  switch (key)
  {
    case GLUT_KEY_LEFT:
      cameraKeys[0] = pressed;
      break;
    case GLUT_KEY_RIGHT:
      cameraKeys[1] = pressed;
      break;
    case GLUT_KEY_UP:
      cameraKeys[2] = pressed;
      break;
    case GLUT_KEY_DOWN:
      cameraKeys[3] = pressed;
      break;
  }
}

void specialKeyboard(int key, int, int)
{
  setCameraKey(key, true);
}

void specialKeyboardUp(int key, int, int)
{
  setCameraKey(key, false);
}

bool updateCamera(float elapsed)
{
  const glm::vec2 direction(static_cast<float>(cameraKeys[1]) - static_cast<float>(cameraKeys[0]),
                            static_cast<float>(cameraKeys[2]) - static_cast<float>(cameraKeys[3]));
  const glm::vec2 targetVelocity = direction * cameraRotationSpeed;
  const float decay = std::exp(-cameraResponse * elapsed);
  const glm::vec2 velocityDifference = cameraAngularVelocity - targetVelocity;
  const glm::vec2 rotation = targetVelocity * elapsed + velocityDifference * ((1.0f - decay) / cameraResponse);

  cameraAngularVelocity = targetVelocity + velocityDifference * decay;
  if (glm::length(cameraAngularVelocity) < 0.01f && glm::length(targetVelocity) == 0.0f)
    cameraAngularVelocity = glm::vec2(0.0f);

  const float previousYaw = cameraYaw;
  const float previousPitch = cameraPitch;
  cameraYaw = std::remainder(cameraYaw + rotation.x, 360.0f);
  cameraPitch = std::max(-85.0f, std::min(85.0f, cameraPitch + rotation.y));

  if ((cameraPitch >= 85.0f && cameraAngularVelocity.y > 0.0f) ||
      (cameraPitch <= -85.0f && cameraAngularVelocity.y < 0.0f))
    cameraAngularVelocity.y = 0.0f;

  return cameraYaw != previousYaw || cameraPitch != previousPitch;
}

void timer(int)
{
  const int now = glutGet(GLUT_ELAPSED_TIME);
  const float elapsed = std::min(0.1f, (now - lastTime) * 0.001f);
  lastTime = now;
  const bool cameraChanged = updateCamera(elapsed);

  if (!paused)
  {
    accumulator += elapsed;
    while (accumulator >= timeStep)
    {
      for (auto & particle : particles)
        updateParticle(particle, timeStep);
      accumulator -= timeStep;
    }
  }

  if (!paused || cameraChanged)
    glutPostRedisplay();

  glutTimerFunc(8, timer, 0);
}

void initialize()
{
  glClearColor(0.08f, 0.08f, 0.09f, 1.0f);
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_LIGHT0);
  glEnable(GL_COLOR_MATERIAL);
  glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  const GLfloat ambient[] = {0.35f, 0.35f, 0.35f, 1.0f};
  const GLfloat diffuse[] = {0.85f, 0.85f, 0.85f, 1.0f};
  glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
  glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);

  resetSimulation();
}

int main(int argc, char ** argv)
{
  glutInit(&argc, argv);
  glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
  glutInitWindowSize(windowWidth, windowHeight);
  glutCreateWindow("Course project - Particle system - Variant 60");

  initialize();
  glutDisplayFunc(display);
  glutReshapeFunc(reshape);
  glutKeyboardFunc(keyboard);
  glutSpecialFunc(specialKeyboard);
  glutSpecialUpFunc(specialKeyboardUp);
  glutTimerFunc(8, timer, 0);
  glutMainLoop();
  return 0;
}
