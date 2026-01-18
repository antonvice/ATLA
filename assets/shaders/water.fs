#version 330

// Input vertex attributes (from vertex shader)
in vec2 fragTexCoord;
in vec4 fragColor;

// Input uniform values
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform float time;

// Output fragment color
out vec4 finalColor;

void main()
{
    vec2 uv = fragTexCoord;
    
    // First sample the base color to see what's actually there
    vec4 baseColor = texture(texture0, uv);
    
    // Check if it's water (Blue-ish color)
    // WATER color in Elements.cpp: {40, 120, 250, 255}
    bool isWater = (baseColor.b > 0.8 && baseColor.r < 0.3);
    bool isIce = (baseColor.b > 0.9 && baseColor.r > 0.6); // Ice: {180, 220, 255}
    
    if (isWater) {
        // Only apply ripple distortion to water pixels
        float ripple = sin(uv.x * 20.0 + time * 5.0) * 0.0015;
        ripple += sin(uv.y * 15.0 + time * 3.0) * 0.0015;
        
        vec4 rippledColor = texture(texture0, uv + ripple);
        
        // Ensure the rippled color is actually still water-like 
        // (prevents water from "bleeding" colors from adjacent rock)
        if (rippledColor.b > 0.7) {
            baseColor = rippledColor;
        }

        // Add a "shimmer" effect
        float shimmer = sin(uv.x * 40.0 + uv.y * 40.0 + time * 8.0) * 0.08 + 0.92;
        baseColor.rgb *= shimmer;
        baseColor.a = 0.9; 
    } else if (isIce) {
        // Sparkle for Ice/Snow
        float sparkle = pow(sin(uv.x * 100.0 + time * 2.0) * sin(uv.y * 100.0 - time * 2.0), 10.0);
        baseColor.rgb += sparkle * 0.2;
    }

    // Rock, Sand, and everything else remains perfectly still
    finalColor = baseColor * fragColor;
}
