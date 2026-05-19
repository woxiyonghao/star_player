$input v_color0

#include <bgfx_shader.sh>

void main()
{
    // 接收来自顶点插值过来的颜色，并涂在屏幕上
    gl_FragColor = v_color0;
}
