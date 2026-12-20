#include <LightEngine.hpp>
#include <object/controls/OrbitControls.hpp>
#include <render/Renderer3D.hpp>
#include <util/PathUtil.hpp>

#include <iostream>

struct Complexity {
	int    iterations;
	double steps;
};

Complexity SIMPLE{2, 250};
Complexity STANDARD{5, 1002};
Complexity ADVSNCED{7, 1500};
Complexity EXTREME{9, 2e3};
Complexity current = STANDARD;

std::string FSHADER_SOURCE, KERNEL;

static bl::LightEngine *g_engine;

const std::string buildKernel(int steps) {
	return "float kernal (vec3 ver) {\n"
	       "   vec3 a;\n"
	       "	float b, c, d, e;\n"
	       "   a = ver;\n"
	       "   for (int i = 0;i < " +
	       std::to_string(steps) + ";i++) {\n"
	                               "       b = length(a);\n"
	                               "       c = atan(a.y, a.x) * 8.0;\n"
	                               "       e = 1.0 / b;\n"
	                               "       d = acos(a.z / b) * 8.0;\n"
	                               "       b = pow(b, 8.0);\n"
	                               "       a = vec3(b * sin(d) * cos(c), b * sin(d) * sin(c), b * cos(d)) + ver;\n"
	                               "       if (b > 6.0) {\n"
	                               "           break;\n"
	                               "       }\n"
	                               "    }\n"
	                               "    return 4.0 - a.x * a.x - a.y * a.y - a.z * a.z;\n"
	                               "}";
}

const std::string getFragShaderSource(double iterations) {
	return "#version 100 \n"
	       "#define PI 3.14159265358979324\n"
	       "#define M_L 0.3819660113\n"
	       "#define M_R 0.6180339887\n"
	       "#define MAXR 8\n"
	       "#define SOLVER 8\n"
	       "precision highp float;\n"
	       "float kernal(vec3 ver);\n"
	       "uniform vec3 right, forward, up, origin;\n"
	       "varying vec3 dir, localdir;\n"
	       "uniform float len;\n"
	       "vec3 ver;\n"
	       "int sign;float v, v1, v2;\n"
	       "float r1, r2, r3, r4, m1, m2, m3, m4;\n"
	       "vec3 n, reflect;\n"
	       "const float step = 0.002;\n"
	       "vec3 color;\n"
	       "void main() {\n"
	       "    color.r = 0.0;\n"
	       "    color.g = 0.0;\n"
	       "    color.b = 0.0;\n"
	       "    sign=0;\n"
	       "    v1 = kernal(origin + dir * (step * len));\n"
	       "    v2 = kernal(origin);\n"
	       "    for (int k = 2; k < " +
	       std::to_string(iterations) + "; k++) {\n"
	                                    "        ver = origin + dir * (step * len * float(k));\n"
	                                    "        v = kernal(ver);\n"
	                                    "        if (v > 0.0 && v1 < 0.0) {\n"
	                                    "            r1 = step * len * float(k - 1);\n"
	                                    "            r2 = step * len * float(k);\n"
	                                    "            m1 = kernal(origin + dir * r1);\n"
	                                    "            m2 = kernal(origin + dir * r2);\n"
	                                    "            for (int l = 0; l < SOLVER; l++) {\n"
	                                    "                r3 = r1 * 0.5 + r2 * 0.5;\n"
	                                    "                m3 = kernal(origin + dir * r3);\n"
	                                    "                if (m3 > 0.0) {\n"
	                                    "                    r2 = r3;\n"
	                                    "                    m2 = m3;\n"
	                                    "                } else {\n"
	                                    "                    r1 = r3;\n"
	                                    "                    m1 = m3;\n"
	                                    "                }\n"
	                                    "            }\n"
	                                    "            if (r3 < 2.0 * len) {\n"
	                                    "                sign = 1;\n"
	                                    "                break;\n"
	                                    "            }\n"
	                                    "        }\n"
	                                    "        if (v < v1 && v1 > v2 && v1 < 0.0 && (v1 * 2.0 > v || v1 * 2.0 > v2)) {\n"
	                                    "            r1 = step * len*float(k - 2);\n"
	                                    "            r2 = step * len*(float(k) - 2.0 + 2.0 * M_L);\n"
	                                    "            r3 = step * len*(float(k) - 2.0 + 2.0 * M_R);\n"
	                                    "            r4 = step * len*float(k);\n"
	                                    "            m2 = kernal(origin + dir * r2);\n"
	                                    "            m3 = kernal(origin + dir * r3);\n"
	                                    "            for (int l = 0; l < MAXR; l++) {\n"
	                                    "                if (m2 > m3) {\n"
	                                    "                    r4 = r3;\n"
	                                    "                    r3 = r2;\n"
	                                    "                    r2 = r4 * M_L + r1 * M_R;\n"
	                                    "                    m3 = m2;\n"
	                                    "                    m2 = kernal(origin + dir * r2);\n"
	                                    "                } else {\n"
	                                    "                    r1 = r2;\n"
	                                    "                    r2 = r3;\n"
	                                    "                r3 = r4 * M_R + r1 * M_L;\n"
	                                    "                m2 = m3;\n"
	                                    "                m3 = kernal(origin + dir * r3);\n"
	                                    "            }\n"
	                                    "        }\n"
	                                    "        if (m2 > 0.0) {\n"
	                                    "            r1 = step * len * float(k - 2);\n"
	                                    "            r2 = r2;\n"
	                                    "            m1 = kernal(origin + dir * r1);\n"
	                                    "            m2 = kernal(origin + dir * r2);\n"
	                                    "            for (int l = 0; l < SOLVER; l++) {\n"
	                                    "                r3 = r1 * 0.5 + r2 * 0.5;\n"
	                                    "                m3 = kernal(origin + dir * r3);\n"
	                                    "                if (m3 > 0.0) {\n"
	                                    "                    r2 = r3;\n"
	                                    "                    m2 = m3;\n"
	                                    "                }\n"
	                                    "                else {\n"
	                                    "                    r1 = r3;\n"
	                                    "                    m1 = m3;\n"
	                                    "                }\n"
	                                    "            }\n"
	                                    "            if (r3 < 2.0 * len&&r3> step*len) {\n"
	                                    "                sign=1;\n"
	                                    "                break;\n"
	                                    "            }\n"
	                                    "        }\n"
	                                    "        else if (m3 > 0.0) {\n"
	                                    "            r1 = step * len*float(k - 2);\n"
	                                    "            r2 = r3;\n"
	                                    "                m1 = kernal(origin + dir * r1);\n"
	                                    "                m2 = kernal(origin + dir * r2);\n"
	                                    "                for (int l = 0; l < SOLVER; l++) {\n"
	                                    "                    r3 = r1 * 0.5 + r2 * 0.5;\n"
	                                    "                    m3 = kernal(origin + dir * r3);\n"
	                                    "                    if (m3 > 0.0) {\n"
	                                    "                        r2 = r3;\n"
	                                    "                        m2 = m3;\n"
	                                    "                    } else {\n"
	                                    "                        r1 = r3;\n"
	                                    "                        m1 = m3;\n"
	                                    "                    }\n"
	                                    "                }\n"
	                                    "                if (r3 < 2.0 * len && r3 > step * len) {\n"
	                                    "                    sign=1;\n"
	                                    "                    break;\n"
	                                    "                }\n"
	                                    "            }\n"
	                                    "        }\n"
	                                    "        v2 = v1;\n"
	                                    "        v1 = v;\n"
	                                    "    }\n"
	                                    "    if (sign==1) {\n"
	                                    "        ver = origin + dir*r3 ;\n"
	                                    "        r1=ver.x*ver.x+ver.y*ver.y+ver.z*ver.z;      n.x = kernal(ver - right * (r3*0.00025)) - kernal(ver + right * (r3*0.00025));\n"
	                                    "        n.y = kernal(ver - up * (r3*0.00025)) - kernal(ver + up * (r3*0.00025));\n"
	                                    "        n.z = kernal(ver + forward * (r3*0.00025)) - kernal(ver - forward * (r3*0.00025));\n"
	                                    "        r3 = n.x*n.x+n.y*n.y+n.z*n.z;\n"
	                                    "        n = n * (1.0 / sqrt(r3));\n"
	                                    "        ver = localdir;\n"
	                                    "        r3 = ver.x*ver.x+ver.y*ver.y+ver.z*ver.z;\n"
	                                    "        ver = ver * (1.0 / sqrt(r3));\n"
	                                    "        reflect = n * (-2.0*dot(ver, n)) + ver;\n"
	                                    "        r3 = reflect.x*0.276+reflect.y*0.920+reflect.z*0.276;\n"
	                                    "        r4 = n.x*0.276+n.y*0.920+n.z*0.276;\n"
	                                    "        r3 = max(0.0,r3);\n"
	                                    "        r3 = r3 * r3*r3*r3;\n"
	                                    "        r3 = r3 * 0.45 + r4 * 0.25 + 0.3;\n"
	                                    "        n.x = sin(r1*10.0)*0.5+0.5;\n"
	                                    "        n.y = sin(r1*10.0+2.05)*0.5+0.5;\n"
	                                    "        n.z = sin(r1*10.0-2.05)*0.5+0.5;\n"
	                                    "        color = n*r3;\n"
	                                    "    }\n"
	                                    "    gl_FragColor = vec4(color.x, color.y, color.z, 1.0);\n"
	                                    "}";
}

void syncShaderSources() {
	FSHADER_SOURCE = getFragShaderSource(current.steps),
	KERNEL         = buildKernel(current.iterations);
}

void startBenchmark() {
}

void stopBenchmark() {
}

void init(bl::Window) {
	syncShaderSources();
}

void render(bl::DrawContext, double, double, float) {
}

int main(int argc, char *argv[]) {
	bl::RunArgs args;
	args.useDebug = true;

	bl::LightEngine engine(args);
	g_engine = &engine;
	engine.drawContext()->loadDebugFont(bl::PathUtil::resolveResource("fonts/monospace.ttf"));
	engine.initialize();

	init(engine.window());

	engine.addRenderCallback(render);

	std::cout << "Argument count: " << argc << '\n';

	for (int i = 0; i < argc; ++i) {
		std::cout << "argv[" << i << "] = " << argv[i] << '\n';
	}

	engine.run();

	if (!engine.isRunning()) {
		std::cout << "engine shutdown okay\n";
		return 0;
	}

	return 1;
}
