// One axis of a separable gaussian. Run it twice, once with direction set to
// (1/width, 0) and once with (0, 1/height).
//
// Five taps using the linear sampling trick: each offset tap sits between two
// texels so the hardware filter folds two samples into one.

uniform sampler2D texture;
uniform vec2 direction;

void main()
{
    vec2 uv = gl_TexCoord[0].xy;

    vec4 sum = texture2D(texture, uv) * 0.2270270270;
    sum += (texture2D(texture, uv + direction * 1.3846153846)
          + texture2D(texture, uv - direction * 1.3846153846)) * 0.3162162162;
    sum += (texture2D(texture, uv + direction * 3.2307692308)
          + texture2D(texture, uv - direction * 3.2307692308)) * 0.0702702703;

    gl_FragColor = vec4(sum.rgb, 1.0);
}
