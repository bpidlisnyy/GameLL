// Final full screen pass over the scene target.
//
// gl_TexCoord[0].xy is normalised by SFML's default vertex stage, and
// "texture" is bound with sf::Shader::CurrentTexture.

uniform sampler2D texture;
uniform sampler2D bloom;
uniform vec2 resolution;
uniform float time;
uniform float vignetteStrength;
uniform float grainStrength;
uniform float bloomStrength;

void main()
{
    vec2 uv = gl_TexCoord[0].xy;
    vec4 color = texture2D(texture, uv);

    // Lighting is already baked in: PostProcessor multiplies the scene by the
    // light map before this pass, so the bloom below comes from the lit image.
    // Bloom is built at a quarter resolution, and sampling it with the same
    // normalised coordinates upscales it for free.
    color.rgb += texture2D(bloom, uv).rgb * bloomStrength;

    // Darken towards the corners. The aspect correction keeps the falloff
    // circular instead of stretching with the window.
    vec2 centered = uv - vec2(0.5);
    float aspect = resolution.x / max(resolution.y, 1.0);
    float dist = length(vec2(centered.x * aspect, centered.y));
    float vignette = smoothstep(0.85, 0.25, dist);
    color.rgb *= mix(1.0, vignette, clamp(vignetteStrength, 0.0, 1.0));

    // Per pixel noise that changes every frame. Cheap hash, no texture needed.
    float noise = fract(sin(dot(uv * resolution + vec2(time), vec2(12.9898, 78.233))) * 43758.5453);
    color.rgb += (noise - 0.5) * grainStrength;

    gl_FragColor = color * gl_Color;
}
