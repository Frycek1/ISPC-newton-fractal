typedef float<2> complex; // [0] = re, [1] = im

// Complex numbers operations
inline complex complex_add(complex a, complex b) {
    complex result = {a[0] + b[0], a[1] + b[1]};
    return result;
}
inline complex complex_sub(complex a, complex b) {
    complex result = {a[0] - b[0], a[1] - b[1]};
    return result;
}
inline complex complex_mul(complex a, complex b) {
    complex result = {a[0] * b[0] - a[1] * b[1],
                      a[0] * b[1] + a[1] * b[0]};
    return result;
}
inline complex complex_mul_scalar(complex a, float scalar) {
    complex result = {a[0] * scalar, a[1] * scalar};
    return result;
}
inline complex complex_div(complex a, complex b) {
    float denominator = b[0] * b[0] + b[1] * b[1];
    complex result = {(a[0] * b[0] + a[1] * b[1]) / denominator,
                      (a[1] * b[0] - a[0] * b[1]) / denominator};
    return result;
}
inline complex complex_pow(complex z, uniform int power) {
    complex result = {1.0f, 0.0f};
    complex base = z;
    uniform int exp = power;
    while (exp > 0) {
        if (exp & 1) {
            result = complex_mul(result, base);
        }
        base = complex_mul(base, base);
        exp >>=1;
    }

    return result;
}

// int<2> : [0] - root index, [1] - iterations
static inline int<2> fractal(varying complex c_start, uniform float rootsRe[], uniform float rootsIm[], uniform int power, uniform int maxIterations) {
    complex z = c_start;
    const uniform float epsilon_sq = 0.001f * 0.001f;
    for (int i = 1; i <= maxIterations; ++i) {
        
        // f(z) = z^n - 1
        // f'(z) = n * z^(n-1)
        // z_{k+1} = z_k - f(z_k) / f'(z_k)
        complex z_power_minus_1 = complex_pow(z, power - 1);
        complex z_power = complex_mul(z_power_minus_1, z);
        complex fz = {z_power[0] - 1.0f, z_power[1]};
        complex fz_derivative = complex_mul_scalar(z_power_minus_1, power); 

        // Check if dividor is almost zero
        float fz_deriv_norm_sq = fz_derivative[0]*fz_derivative[0] + fz_derivative[1]*fz_derivative[1];
        if (fz_deriv_norm_sq < 1e-20f) { 
             break;
        }

        complex fraction = complex_div(fz, fz_derivative); 
        complex z_new = complex_sub(z, fraction);

        for (uniform int j = 0; j < power; ++j){
            float dr = z_new[0] - rootsRe[j];
            float di = z_new[1] - rootsIm[j];

            if (dr * dr + di * di < epsilon_sq){
                int<2> result;
                result[0] = j;
                result[1] = i;
                return result;
            }
        }

        z = z_new;
    }

    // If root not found set closest
    int<2> result;
    result[0] = 0;
    result[1] = maxIterations;
    float min_dist = 1e20f;
    for (uniform int j = 0; j < power; ++j){
        float dr = z[0] - rootsRe[j];
        float di = z[1] - rootsIm[j];
        float dist_sq = dr * dr + di * di; 
        
        if (dist_sq < min_dist){
            min_dist = dist_sq;
            result[0] = j;
        }
    }
    return result;
}

// Calculate pixel color (rootIndex, iterations) -> HSV -> RGB
static inline unsigned int get_color(int rootIndex, int iterations, uniform int maxIterations, uniform int power) {
    float hueStep = 360.0f / power;
    float hue = rootIndex * hueStep;
    float saturation = 1.0f;
    
    // Logarithmic color scaling
    //float normIter = 1.0f - log((float)iterations + 1.0f) / log((float)maxIterations + 1.0f);

    // Square root color scaling
    float normIter = 1 - sqrt((float)iterations / (float)maxIterations);
    float value = iterations >= maxIterations ? 0.0f : normIter;
    
    float c = value * saturation;
    float hue_prime = hue / 60.0f;
    float x = c * (1.0f - abs(fmod(hue_prime, 2.0f) - 1.0f));
    float m = value - c;

    float r_prime, g_prime, b_prime;

    if (hue < 60) {
        r_prime = c; g_prime = x; b_prime = 0;
    } else if (hue < 120) {
        r_prime = x; g_prime = c; b_prime = 0;
    } else if (hue < 180) {
        r_prime = 0; g_prime = c; b_prime = x;
    } else if (hue < 240) {
        r_prime = 0; g_prime = x; b_prime = c;
    } else if (hue < 300) {
        r_prime = x; g_prime = 0; b_prime = c;
    } else {
        r_prime = c; g_prime = 0; b_prime = x;
    }

    int r_8 = (int)((r_prime + m) * 255);
    int g_8 = (int)((g_prime + m) * 255);
    int b_8 = (int)((b_prime + m) * 255);
    int rgba = (r_8 << 16) | (g_8 << 8) | b_8;
    return rgba;
}

export void fractal_ispc(uniform float x0, uniform float y0,
                            uniform float x1, uniform float y1,
                            uniform int width, uniform int height,
                            uniform int maxIterations,
                            uniform int power,
                            uniform float rootsRe[],
                            uniform float rootsIm[],
                            uniform unsigned int pixels[]) 
{
    uniform float dx = (x1 - x0) / width;
    uniform float dy = (y1 - y0) / height;
    foreach (j = 0 ... height, i = 0 ... width) {
        complex z = { x0 + i * dx, y0 + j * dy };
        int<2> result = fractal(z, rootsRe, rootsIm, power, maxIterations);
        pixels[j * width + i] = get_color(result[0], result[1], maxIterations, power);
    }
}
