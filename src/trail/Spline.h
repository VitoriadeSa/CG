#pragma once
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

// Spline cúbica natural baseada em interpolationspline3D
// Adaptada para glm::vec3 com Derivative() para a tangente; pontos consecutivos devem diferir

// Resolvedor paramétrico 1D (spline cúbica natural por troços)
class Parametric1DSpline {
private:
    std::vector<float> t_vec, val_vec, a, b, c, d;
    size_t n = 0;
public:
	// Calcula os coeficientes (a, b, c, d) de cada segmento resolvendo o sistema tridiagonal
    void Build(const std::vector<float>& t_params, const std::vector<float>& values) {
        n = t_params.size();
        if (n < 2) return;
        t_vec = t_params; val_vec = values;
        a.resize(n); b.resize(n - 1); c.resize(n); d.resize(n - 1);
        
        for (size_t i = 0; i < n; ++i) a[i] = val_vec[i];
		
        // Comprimentos dos intervalos paramétricos h[i] = t_{i+1} - t_i
        std::vector<float> h(n - 1);
        for (size_t i = 0; i < n - 1; ++i) h[i] = t_vec[i + 1] - t_vec[i];
        
		// Termos independentes alpha[i] da continuidade da 2.ª derivada
        std::vector<float> alpha(n - 1, 0.0f);
        for (size_t i = 1; i < n - 1; ++i) {
            alpha[i] = (3.0f / h[i]) * (a[i + 1] - a[i]) - (3.0f / h[i - 1]) * (a[i] - a[i - 1]);
        }
        
		// Eliminação de Thomas (varredura progressiva) para obter os momentos internos
        std::vector<float> l(n, 1.0f), mu(n, 0.0f), z(n, 0.0f);
        for (size_t i = 1; i < n - 1; ++i) {
            l[i] = 2.0f * (t_vec[i + 1] - t_vec[i - 1]) - h[i - 1] * mu[i - 1];
            mu[i] = h[i] / l[i];
            z[i] = (alpha[i] - h[i - 1] * z[i - 1]) / l[i];
        }
        
		// Condição de fronteira natural (segunda derivada nula nas extremidades) e substituição regressiva
        c[n - 1] = 0.0f;
        for (int i = static_cast<int>(n) - 2; i >= 0; --i) {
            c[i] = z[i] - mu[i] * c[i + 1];
            b[i] = (a[i + 1] - a[i]) / h[i] - h[i] * (c[i + 1] + 2.0f * c[i]) / 3.0f;
            d[i] = (c[i + 1] - c[i]) / (3.0f * h[i]);
        }
    }
    
    // Localiza o índice do segmento que contém t_val
    size_t Segment(float t_val) const {
        auto it = std::upper_bound(t_vec.begin(), t_vec.end(), t_val);
        size_t idx = (it == t_vec.begin()) ? 0 : std::distance(t_vec.begin(), it) - 1;
        return std::min(idx, n - 2);
    }

	// Avalia o polinómio cúbico S_i(dt) = a + b*dt + c*dt^2 + d*dt^3
    float Evaluate(float t_val) const {
        if (n < 2) return 0.0f;
        size_t i = Segment(t_val);
        float dt = t_val - t_vec[i];
        return a[i] + b[i] * dt + c[i] * dt * dt + d[i] * dt * dt * dt;
    }

    // Avalia a 1.ª derivada S'_i(dt) = b + 2*c*dt + 3*d*dt^2 no segmento ativo
    float Derivative(float t_val) const {
        if (n < 2) return 0.0f;
        size_t i = Segment(t_val);
        float dt = t_val - t_vec[i];
        return b[i] + 2.0f * c[i] * dt + 3.0f * d[i] * dt * dt;
    }
};

// Spline paramétrica 3D completa (parametrização por comprimento de corda)
class NaturalCubicSpline3D {
private:
    Parametric1DSpline splineX, splineY, splineZ;
    float maxT = 0.0f;
public:
	// Constrói três splines 1D (X, Y, Z) acumulando a distância euclidiana entre pontos
    void BuildSpline(const std::vector<glm::vec3>& points) {
        size_t n = points.size();
        if (n < 2) return;

        std::vector<float> t_params(n, 0.0f);
        std::vector<float> x_vals(n), y_vals(n), z_vals(n);
        
        x_vals[0] = points[0].x; y_vals[0] = points[0].y; z_vals[0] = points[0].z;
        for (size_t i = 1; i < n; ++i) {
            float dx = points[i].x - points[i - 1].x;
            float dy = points[i].y - points[i - 1].y;
            float dz = points[i].z - points[i - 1].z;
			// Acumula o comprimento da corda para parametrizar o percurso de forma mais uniforme
            t_params[i] = t_params[i - 1] + std::sqrt(dx * dx + dy * dy + dz * dz);
            x_vals[i] = points[i].x; y_vals[i] = points[i].y; z_vals[i] = points[i].z;
        }
        maxT = t_params.back();

        splineX.Build(t_params, x_vals);
        splineY.Build(t_params, y_vals);
        splineZ.Build(t_params, z_vals);
    }

	// Posição P(t) na curva 3D
    glm::vec3 Evaluate(float t_val) const {
        return { splineX.Evaluate(t_val), splineY.Evaluate(t_val), splineZ.Evaluate(t_val) };
    }
	
	// Vetor tangente não normalizado P'(t) para orientação da câmara/bicicleta
    glm::vec3 Derivative(float t_val) const {
        return { splineX.Derivative(t_val), splineY.Derivative(t_val), splineZ.Derivative(t_val) };
    }
    float GetMaxT() const { return maxT; }
};
