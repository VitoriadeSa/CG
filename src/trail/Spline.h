#pragma once
// Natural cubic spline from interpolationspline3D (Abel J. P. Gomes + IA).
// Changes: uses glm::vec3, and adds Derivative() for the tangent.
// Consecutive control points must be different.
#include <glm/glm.hpp>
#include <algorithm>
#include <cmath>
#include <vector>

// --- 1D PARAMETRIC SOLVER ---
class Parametric1DSpline {
private:
    std::vector<float> t_vec, val_vec, a, b, c, d;
    size_t n = 0;
public:
    void Build(const std::vector<float>& t_params, const std::vector<float>& values) {
        n = t_params.size();
        if (n < 2) return;
        t_vec = t_params; val_vec = values;
        a.resize(n); b.resize(n - 1); c.resize(n); d.resize(n - 1);
        
        for (size_t i = 0; i < n; ++i) a[i] = val_vec[i];
        
        std::vector<float> h(n - 1);
        for (size_t i = 0; i < n - 1; ++i) h[i] = t_vec[i + 1] - t_vec[i];
        
        std::vector<float> alpha(n - 1, 0.0f);
        for (size_t i = 1; i < n - 1; ++i) {
            alpha[i] = (3.0f / h[i]) * (a[i + 1] - a[i]) - (3.0f / h[i - 1]) * (a[i] - a[i - 1]);
        }
        
        std::vector<float> l(n, 1.0f), mu(n, 0.0f), z(n, 0.0f);
        for (size_t i = 1; i < n - 1; ++i) {
            l[i] = 2.0f * (t_vec[i + 1] - t_vec[i - 1]) - h[i - 1] * mu[i - 1];
            mu[i] = h[i] / l[i];
            z[i] = (alpha[i] - h[i - 1] * z[i - 1]) / l[i];
        }
        
        c[n - 1] = 0.0f;
        for (int i = static_cast<int>(n) - 2; i >= 0; --i) {
            c[i] = z[i] - mu[i] * c[i + 1];
            b[i] = (a[i + 1] - a[i]) / h[i] - h[i] * (c[i + 1] + 2.0f * c[i]) / 3.0f;
            d[i] = (c[i + 1] - c[i]) / (3.0f * h[i]);
        }
    }
    
    // Index of the segment that contains t_val
    size_t Segment(float t_val) const {
        auto it = std::upper_bound(t_vec.begin(), t_vec.end(), t_val);
        size_t idx = (it == t_vec.begin()) ? 0 : std::distance(t_vec.begin(), it) - 1;
        return std::min(idx, n - 2);
    }

    float Evaluate(float t_val) const {
        if (n < 2) return 0.0f;
        size_t i = Segment(t_val);
        float dt = t_val - t_vec[i];
        return a[i] + b[i] * dt + c[i] * dt * dt + d[i] * dt * dt * dt;
    }

    // First derivative of the cubic in the same segment
    float Derivative(float t_val) const {
        if (n < 2) return 0.0f;
        size_t i = Segment(t_val);
        float dt = t_val - t_vec[i];
        return b[i] + 2.0f * c[i] * dt + 3.0f * d[i] * dt * dt;
    }
};

// --- COMPLETE 3D PARAMETRIC SPLINE ---
class NaturalCubicSpline3D {
private:
    Parametric1DSpline splineX, splineY, splineZ;
    float maxT = 0.0f;
public:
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
            t_params[i] = t_params[i - 1] + std::sqrt(dx * dx + dy * dy + dz * dz);
            x_vals[i] = points[i].x; y_vals[i] = points[i].y; z_vals[i] = points[i].z;
        }
        maxT = t_params.back();

        splineX.Build(t_params, x_vals);
        splineY.Build(t_params, y_vals);
        splineZ.Build(t_params, z_vals);
    }

    glm::vec3 Evaluate(float t_val) const {
        return { splineX.Evaluate(t_val), splineY.Evaluate(t_val), splineZ.Evaluate(t_val) };
    }
    glm::vec3 Derivative(float t_val) const {
        return { splineX.Derivative(t_val), splineY.Derivative(t_val), splineZ.Derivative(t_val) };
    }
    float GetMaxT() const { return maxT; }
};
