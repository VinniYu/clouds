#include "CLOUD_SIM.h"

#include <cmath>

using namespace std;
using namespace glm;

///////////////////////////////////////////////////////////////////////////
// Utility
///////////////////////////////////////////////////////////////////////////
static float smoothMin(float a, float b, float k) {
	float h = glm::clamp(0.5f + 0.5f * (b - a) / k, 0.0f, 1.0f);
	return glm::mix(b, a, h) - k * h * (1.0f - h);
}

static float hashFloat(const vec3& p) {
	return glm::fract(sin(dot(p, vec3(12.9898f, 78.233f, 45.164f))) * 43758.5453f);
}

///////////////////////////////////////////////////////////////////////////
// Constructor / Destructor
///////////////////////////////////////////////////////////////////////////
CloudSim::CloudSim()
	: displayTexture(0),
	  camTarget(0.0f, 15.0f, 0.0f),
	  camTheta(0.0f),
	  camPhi(-0.52f),
	  camRadius(30.0f),
	  elapsedTime(0.0f),
	  cloudType(CUMULUS),
	  needsRecompute(true)
{
	pixelBuffer.resize(RENDER_WIDTH * RENDER_HEIGHT * 3, 0);
	perlin::init();
}

CloudSim::~CloudSim() {
	if (displayTexture)
		glDeleteTextures(1, &displayTexture);
}

///////////////////////////////////////////////////////////////////////////
// Initialization
///////////////////////////////////////////////////////////////////////////
void CloudSim::initRenderer() {
	glGenTextures(1, &displayTexture);
	glBindTexture(GL_TEXTURE_2D, displayTexture);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, RENDER_WIDTH, RENDER_HEIGHT,
				 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);
	glBindTexture(GL_TEXTURE_2D, 0);
}

///////////////////////////////////////////////////////////////////////////
// Cloud type switching
///////////////////////////////////////////////////////////////////////////
void CloudSim::setCloudType(CloudType type) {
	if (type == cloudType) return;
	cloudType = type;
	needsRecompute = true;

	// adjust camera for each type -- ground level, looking up from afar
	switch (cloudType) {
	case CUMULUS:
		camTarget = vec3(0.0f, 15.0f, 0.0f);
		camPhi = -0.52f;
		camRadius = 30.0f;
		break;
	case CIRRUS:
		camTarget = vec3(0.0f, 25.0f, 0.0f);
		camPhi = -0.67f;
		camRadius = 40.0f;
		break;
	case STRATUS:
		camTarget = vec3(0.0f, 10.0f, 0.0f);
		camPhi = -0.41f;
		camRadius = 25.0f;
		break;
	}
}

///////////////////////////////////////////////////////////////////////////
// Camera
///////////////////////////////////////////////////////////////////////////
vec3 CloudSim::getCamPosition() const {
	float x = camRadius * cos(camPhi) * sin(camTheta);
	float y = camRadius * sin(camPhi);
	float z = camRadius * cos(camPhi) * cos(camTheta);
	return camTarget + vec3(x, y, z);
}

mat4 CloudSim::getViewMatrix() const {
	return lookAt(getCamPosition(), camTarget, vec3(0.0f, 1.0f, 0.0f));
}

void CloudSim::rotateCamLeft()  { camTheta -= radians(CAM_ROT_DEG); needsRecompute = true; }
void CloudSim::rotateCamRight() { camTheta += radians(CAM_ROT_DEG); needsRecompute = true; }

void CloudSim::rotateCamUp() {
	camPhi = glm::clamp(camPhi + radians(CAM_ROT_DEG),
						-radians(89.0f), radians(89.0f));
	needsRecompute = true;
}

void CloudSim::rotateCamDown() {
	camPhi = glm::clamp(camPhi - radians(CAM_ROT_DEG),
						-radians(89.0f), radians(89.0f));
	needsRecompute = true;
}

void CloudSim::zoomIn()  { camRadius = glm::max(camRadius - 1.0f, 5.0f); needsRecompute = true; }
void CloudSim::zoomOut() { camRadius = glm::min(camRadius + 1.0f, 60.0f); needsRecompute = true; }

///////////////////////////////////////////////////////////////////////////
// Sky
///////////////////////////////////////////////////////////////////////////
vec3 CloudSim::skyColor(const vec3& rd) const {
	// anime-style blue sky
	vec3 top = vec3(0.25f, 0.45f, 0.95f);
	vec3 bot = vec3(0.65f, 0.82f, 1.0f);
	float t = glm::clamp(rd.y * 0.7f + 0.35f, 0.0f, 1.0f);
	vec3 col = glm::mix(bot, top, t);
	return col;
}

///////////////////////////////////////////////////////////////////////////
// Density dispatch
///////////////////////////////////////////////////////////////////////////
float CloudSim::sceneDensity(const vec3& p) const {
	switch (cloudType) {
	case CUMULUS:  return cumulusDensity(p);
	case CIRRUS:   return cirrusDensity(p);
	case STRATUS:  return stratusDensity(p);
	}
	return 0.0f;
}

///////////////////////////////////////////////////////////////////////////
// Helper: single cumulus cluster SDF (big puffy lobes)
///////////////////////////////////////////////////////////////////////////
static float cumulusClusterSDF(const vec3& lp) {
	if (lp.y < -0.5f) return 999.0f;

	// large base
	float d = length(lp / vec3(6.0f, 2.0f, 5.0f)) - 1.0f;
	// big top billow
	d = smoothMin(d, length((lp - vec3(0.0f, 3.5f, 0.0f)) / vec3(4.0f, 4.0f, 3.5f)) - 1.0f, 1.5f);
	// left lobe
	d = smoothMin(d, length((lp - vec3(-3.5f, 1.5f, 0.5f)) / vec3(3.5f, 2.8f, 3.0f)) - 1.0f, 1.2f);
	// right lobe
	d = smoothMin(d, length((lp - vec3(4.0f, 1.0f, -0.3f)) / vec3(3.0f, 2.5f, 2.8f)) - 1.0f, 1.2f);
	// upper-left billow
	d = smoothMin(d, length((lp - vec3(-1.5f, 5.0f, 0.8f)) / vec3(2.5f, 2.5f, 2.2f)) - 1.0f, 1.0f);
	// upper-right billow
	d = smoothMin(d, length((lp - vec3(2.0f, 4.5f, -0.5f)) / vec3(2.2f, 2.3f, 2.0f)) - 1.0f, 1.0f);
	// front bulge
	d = smoothMin(d, length((lp - vec3(0.5f, 1.0f, 3.5f)) / vec3(2.5f, 2.0f, 2.5f)) - 1.0f, 0.8f);
	// back extension
	d = smoothMin(d, length((lp - vec3(-1.0f, 0.5f, -3.0f)) / vec3(2.8f, 1.8f, 2.2f)) - 1.0f, 0.8f);

	// flat bottom
	d = glm::max(d, -(lp.y + 0.5f));
	return d;
}

///////////////////////////////////////////////////////////////////////////
// CUMULUS: multiple big fluffy cloud formations
///////////////////////////////////////////////////////////////////////////
float CloudSim::cumulusDensity(const vec3& p) const {
	// many cloud clusters filling the sky
	static const vec3 centers[] = {
		vec3(0.0f,   15.0f,  0.0f),
		vec3(-18.0f, 14.0f,  5.0f),
		vec3(15.0f,  13.5f, -3.0f),
		vec3(-8.0f,  16.0f, -12.0f),
		vec3(10.0f,  14.5f,  10.0f),
		vec3(-25.0f, 13.0f, -5.0f),
		vec3(28.0f,  14.0f,  2.0f),
		vec3(5.0f,   15.5f, -18.0f),
		vec3(-12.0f, 13.5f,  15.0f),
		vec3(20.0f,  15.0f, -14.0f),
	};
	static const float scales[] = {
		1.0f, 0.75f, 0.85f, 0.65f, 0.7f,
		0.6f, 0.55f, 0.7f, 0.5f, 0.6f
	};
	static const int NUM_CLOUDS = 10;

	float bestD = 999.0f;
	for (int c = 0; c < NUM_CLOUDS; c++) {
		vec3 lp = (p - centers[c]) / scales[c];
		float d = cumulusClusterSDF(lp) * scales[c];
		bestD = glm::min(bestD, d);
	}

	if (bestD > 0.8f) return 0.0f;

	// low-frequency noise for big bold billows
	vec3 q = p * 0.35f;
	float f;
	f  = 0.5000f * perlin::noise3(q.x, q.y, q.z); q = q * 2.02f;
	f += 0.2500f * perlin::noise3(q.x, q.y, q.z); q = q * 2.03f;
	f += 0.1250f * perlin::noise3(q.x, q.y, q.z); q = q * 2.01f;
	f += 0.0625f * perlin::noise3(q.x, q.y, q.z);

	float density = -bestD + f * 2.0f;
	return glm::clamp(density, 0.0f, 1.0f);
}

///////////////////////////////////////////////////////////////////////////
// CIRRUS: thin, wispy, high-altitude streaks
///////////////////////////////////////////////////////////////////////////
float CloudSim::cirrusDensity(const vec3& p) const {
	float layerY = p.y - 25.0f;
	if (abs(layerY) > 1.5f) return 0.0f;

	float vFalloff = exp(-layerY * layerY * 3.0f);

	vec3 q = vec3(p.x * 0.3f, p.y * 2.0f, p.z * 0.15f);
	float f;
	f  = 0.5000f * perlin::noise3(q.x, q.y, q.z); q = q * 2.02f;
	f += 0.2500f * perlin::noise3(q.x, q.y, q.z); q = q * 2.03f;
	f += 0.1250f * perlin::noise3(q.x, q.y, q.z); q = q * 2.01f;
	f += 0.0625f * perlin::noise3(q.x, q.y, q.z);

	float density = (f - 0.05f) * 3.0f * vFalloff;
	return glm::clamp(density, 0.0f, 1.0f);
}

///////////////////////////////////////////////////////////////////////////
// STRATUS: flat, uniform, wide blanket layer
///////////////////////////////////////////////////////////////////////////
float CloudSim::stratusDensity(const vec3& p) const {
	float layerY = p.y - 10.0f;
	if (abs(layerY) > 2.0f) return 0.0f;

	float vFalloff = exp(-layerY * layerY * 1.5f);

	vec3 q = p * 0.4f;
	float f;
	f  = 0.5000f * perlin::noise3(q.x, q.y, q.z); q = q * 2.02f;
	f += 0.2500f * perlin::noise3(q.x, q.y, q.z); q = q * 2.03f;
	f += 0.1250f * perlin::noise3(q.x, q.y, q.z); q = q * 2.01f;
	f += 0.0625f * perlin::noise3(q.x, q.y, q.z);

	float density = (0.3f + f * 0.8f) * vFalloff;
	return glm::clamp(density, 0.0f, 1.0f);
}

///////////////////////////////////////////////////////////////////////////
// Volumetric raymarching
///////////////////////////////////////////////////////////////////////////
vec4 CloudSim::raymarch(const vec3& ro, const vec3& rd) const {
	vec4 sum(0.0f);

	// skip empty space: jump to where ray enters the cloud layer's y-range
	float yMin, yMax;
	switch (cloudType) {
	case CUMULUS:  yMin = 11.0f; yMax = 25.0f; break;
	case CIRRUS:   yMin = 23.5f; yMax = 26.5f; break;
	case STRATUS:  yMin = 8.0f;  yMax = 12.0f; break;
	}

	float tStart = 0.0f;
	if (rd.y > 0.001f) {
		tStart = glm::max((yMin - ro.y) / rd.y, 0.0f);
	} else if (rd.y < -0.001f) {
		tStart = glm::max((yMax - ro.y) / rd.y, 0.0f);
	}

	float t = tStart + MARCH_SIZE * hashFloat(rd);

	for (int i = 0; i < MAX_STEPS; i++) {
		if (t > MAX_DIST || sum.a > 0.99f) break;

		vec3 pos = ro + t * rd;
		float den = sceneDensity(pos);

		if (den > 0.01f) {
			// IQ-style directional derivative lighting
			float dif = glm::clamp(
				(den - sceneDensity(pos + 0.3f * sunDir)) / 0.6f,
				0.0f, 1.0f);

			// cool ambient + bright directional
			vec3 lin = vec3(0.6f, 0.62f, 0.7f)
					 + vec3(1.0f, 0.95f, 0.85f) * 0.9f * dif;

			// anime white to blue-grey
			vec3 bright = vec3(1.15f, 1.12f, 1.1f);
			vec3 dark   = vec3(0.7f, 0.72f, 0.78f);
			vec3 baseColor = glm::mix(bright, dark, den);

			vec4 col(baseColor * lin, den);

			// thinner alpha for cirrus
			float alphaScale = (cloudType == CIRRUS) ? 0.3f : 0.5f;
			col.w *= alphaScale;

			// premultiplied alpha compositing
			col = vec4(vec3(col) * col.w, col.w);
			sum = sum + col * (1.0f - sum.a);
		}

		t += MARCH_SIZE;
	}

	// normalize color by accumulated alpha
	if (sum.w > 0.001f)
		sum = vec4(vec3(sum) / (0.001f + sum.w), sum.w);

	return glm::clamp(sum, 0.0f, 1.0f);
}

///////////////////////////////////////////////////////////////////////////
// compute() -- per-pixel CPU raymarching
///////////////////////////////////////////////////////////////////////////
void CloudSim::compute() {
	if (!needsRecompute) return;
	needsRecompute = false;

	elapsedTime = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;

	vec3 camPos = getCamPosition();

	// build camera basis from view matrix
	float aspect = (float)RENDER_WIDTH / (float)RENDER_HEIGHT;
	float fovRad = radians(CAM_FOV);
	float halfH = tan(fovRad * 0.5f);
	float halfW = halfH * aspect;

	mat4 view = getViewMatrix();
	mat4 invView = inverse(view);
	vec3 camRight   =  vec3(invView[0]);
	vec3 camUp      =  vec3(invView[1]);
	vec3 camForward = -vec3(invView[2]);

	// sun from upper-right
	sunDir = normalize(vec3(-0.5f, 0.7f, -0.3f));

	for (int y = 0; y < RENDER_HEIGHT; y++) {
		for (int x = 0; x < RENDER_WIDTH; x++) {
			// NDC coordinates
			float u = (2.0f * (x + 0.5f) / RENDER_WIDTH  - 1.0f) * halfW;
			float v = (2.0f * (y + 0.5f) / RENDER_HEIGHT - 1.0f) * halfH;

			vec3 rd = normalize(camForward + u * camRight + v * camUp);

			// raymarch the cloud volume
			vec4 cloud = raymarch(camPos, rd);

			// compositing: sky + cloud blend
			vec3 sky = skyColor(rd);
			vec3 finalColor = glm::mix(sky, vec3(cloud), cloud.a);

			// gamma correction
			finalColor = pow(clamp(finalColor, 0.0f, 1.0f), vec3(1.0f / 2.2f));

			// write to pixel buffer (RGB)
			int idx = (y * RENDER_WIDTH + x) * 3;
			pixelBuffer[idx + 0] = (unsigned char)(finalColor.r * 255.0f);
			pixelBuffer[idx + 1] = (unsigned char)(finalColor.g * 255.0f);
			pixelBuffer[idx + 2] = (unsigned char)(finalColor.b * 255.0f);
		}
	}
}

///////////////////////////////////////////////////////////////////////////
// render() -- upload pixel buffer to texture, draw fullscreen quad
///////////////////////////////////////////////////////////////////////////
void CloudSim::render() {
	glEnable(GL_TEXTURE_2D);
	glBindTexture(GL_TEXTURE_2D, displayTexture);
	glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0,
					RENDER_WIDTH, RENDER_HEIGHT,
					GL_RGB, GL_UNSIGNED_BYTE,
					pixelBuffer.data());

	// draw fullscreen textured quad
	glMatrixMode(GL_PROJECTION);
	glLoadIdentity();
	glOrtho(-1, 1, -1, 1, -1, 1);

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	glBegin(GL_QUADS);
		glTexCoord2f(0.0f, 0.0f); glVertex2f(-1.0f, -1.0f);
		glTexCoord2f(1.0f, 0.0f); glVertex2f( 1.0f, -1.0f);
		glTexCoord2f(1.0f, 1.0f); glVertex2f( 1.0f,  1.0f);
		glTexCoord2f(0.0f, 1.0f); glVertex2f(-1.0f,  1.0f);
	glEnd();

	glDisable(GL_TEXTURE_2D);
}
