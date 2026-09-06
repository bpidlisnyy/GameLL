// Keeps only what is brighter than the threshold, so the blur that follows has
// something to smear. Everything below the threshold goes to black.

uniform sampler2D texture;
uniform float threshold;

void main()
{
    vec4 color = texture2D(texture, gl_TexCoord[0].xy);
    float luma = dot(color.rgb, vec3(0.2126, 0.7152, 0.0722));

    // Rescale so a pixel just over the threshold starts at zero rather than
    // popping in at full strength.
    float keep = max(luma - threshold, 0.0) / max(1.0 - threshold, 0.0001);

    gl_FragColor = vec4(color.rgb * keep, 1.0);
}
