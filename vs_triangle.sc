$input a_position, a_color0
$output v_color0

#include <bgfx_shader.sh>

void main()
{
    // 直接使用传入的 2D/3D 坐标，不做复杂的矩阵变换
    gl_Position = vec4(a_position, 1.0);
    v_color0 = a_color0;
}
