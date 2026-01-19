#version 330

// Input vertex attributes
in vec2 fragTexCoord;
in vec4 fragColor;

// Input uniform values
uniform sampler2D texture0;
uniform sampler2D dataTex;   // Pixel Data: R=ID, G=Temp, B=Pressure
uniform float time;

// Output fragment color
out vec4 finalColor;

// Simple pseudo-random for noise
float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453123);
}

// 2D Noise for wispy effects
float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    vec2 u = f*f*(3.0-2.0*f);
    return mix(mix(hash(i + vec2(0.0,0.0)), hash(i + vec2(1.0,0.0)), u.x),
               mix(hash(i + vec2(0.0,1.0)), hash(i + vec2(1.0,1.0)), u.x), u.y);
}

void main()
{
    vec2 uv = fragTexCoord;
    
    // 1. Sample Physics Data
    vec4 data = texture(dataTex, uv);
    int id = int(data.r * 255.0 + 0.5);
    float temp = data.g * 255.0 - 40.0; // Remapped from G (0..255) to temp (-40..215)
    float pressure = data.b;

    // --- HEAT HAZE DISTORTION ---
    // Mimic air refraction over hot pixels
    if (temp > 70.0) {
        float hazeIntensity = clamp((temp - 70.0) / 300.0, 0.0, 1.0);
        float speed = 8.0;
        uv.x += sin(uv.y * 80.0 + time * speed) * 0.0015 * hazeIntensity;
        uv.y += cos(uv.x * 80.0 + time * speed) * 0.0008 * hazeIntensity;
    }

    // 2. Sample Base Visuals with distorted UVs
    vec4 baseColor = texture(texture0, uv);
    
    // ELEMENT LOGIC (using Data Texture for 100% accuracy)
    // 3=Water, 5=Fire, 6=Ice, 7=Steam, 8=Lava
    
    if (id == 3) { // WATER
        // ripple distortion
        float ripple = sin(uv.x * 25.0 + time * 6.0) * 0.0012;
        ripple += sin(uv.y * 20.0 + time * 4.0) * 0.0012;
        
        vec4 rippledColor = texture(texture0, uv + ripple);
        // Only take the ripple if it's still sampling water
        if (int(texture(dataTex, uv + ripple).r * 255.0 + 0.5) == 3) {
            baseColor = rippledColor;
        }

        // Shimmer highlights
        float shimmer = sin(uv.x * 50.0 + uv.y * 40.0 + time * 10.0) * 0.08 + 0.92;
        baseColor.rgb *= shimmer;
        baseColor.a = 0.88; 
    } 
    else if (id == 6 || id == 16) { // ICE or SNOW (re-checking Snow ID)
        float sparkle = pow(sin(uv.x * 120.0 + time * 3.0) * sin(uv.y * 120.0 - time * 3.0), 12.0);
        baseColor.rgb += sparkle * 0.2;
    }
    else if (id == 5) { // FIRE
        // Pulsing flickering core
        float flicker = sin(time * 35.0 + hash(uv * 10.0)) * 0.25 + 0.75;
        baseColor.rgb *= (1.5 * flicker);
        baseColor.a = 1.0;
    }
    else if (id == 7 || id == 26) { // STEAM (7) or SMOKE (26)
        // Volumetric Wispy Vapor logic
        float n = noise(uv * 35.0 + vec2(time * 0.4, -time * 1.2));
        float mask = smoothstep(0.15, 0.85, n);
        
        // Soften edges and modulate alpha
        baseColor.a *= (mask * 0.75);
        baseColor.rgb += vec3(0.05); // Slight brightening for vapor
    }
    else if (id == 8) { // LAVA
        // Slow glowing flow
        float flow = sin(uv.y * 15.0 - time * 2.0) * 0.1 + 0.9;
        baseColor.rgb *= flow;
    }

    finalColor = baseColor * fragColor;
}
