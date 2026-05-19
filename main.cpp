#include <iostream>
#include <string>
// 必须引入，用于读取二进制文件
#include <fstream>
// 导入bgfc
#include <bgfx/bgfx.h>
// 导入平台信息
#include <bgfx/platform.h>
/*
 作用：启用 GLFW 的 macOS 原生接口，允许获取 Cocoa 窗口句柄。
 这个宏必须在 #include <GLFW/glfw3native.h> 之前 定义。
 它让 glfwGetCocoaWindow() 等函数可用，返回 NSWindow* 或 NSView* 对象。
 用途：bgfx 需要知道渲染到哪个原生窗口上。通过 glfwGetCocoaWindow(glfwWindow) 获取句柄后，再传给 bgfx::setPlatformData。
 */
#define GLFW_EXPOSE_NATIVE_COCOA

// 阻止 GLFW 自动包含 OpenGL 头文件。
#define GLFW_INCLUDE_NONE

/*
 作用：GLFW 库的主头文件。
 提供窗口创建、事件循环、键盘/鼠标输入、OpenGL 上下文管理（虽然我们用 bgfx 不直接使用 OpenGL，但 GLFW 仍然需要初始化窗口）。
 包含 glfwInit()、glfwCreateWindow()、glfwPollEvents() 等核心函数。
 注意：由于前面定义了 GLFW_INCLUDE_NONE，这个头文件不会自动包含 OpenGL 相关的东西，只提供窗口和输入 API。
 */
#include <GLFW/glfw3.h>

/*
 作用：提供跨平台的原生窗口句柄获取函数。
 在不同平台上，它对应不同的函数：
 macOS: glfwGetCocoaWindow()
 Windows: glfwGetWin32Window()
 Linux (X11): glfwGetX11Window()
 结合上一个宏 GLFW_EXPOSE_NATIVE_COCOA，就能在 macOS 上拿到 NSWindow*。
 必要性：bgfx 需要平台特定的窗口句柄，这个头文件是桥梁。
 */
#include <GLFW/glfw3native.h>


// 1. 定义顶点结构体
struct PosColorVertex {
    float m_x;
    float m_y;
    float m_z;
    uint32_t m_abgr; // 颜色值，使用 ABGR 格式(uint32_t保证在所有平台上都占用32位字节)
    
    // 告诉 bgfx 数据的内部排列方式
    static void init(){
        /*
         ms_layout.begin()
         作用：开始定义顶点布局，重置内部状态。
         返回值：返回 bgfx::VertexLayout& 自身，支持链式调用。
         必须调用：在添加任何属性之前必须先调用 begin()。
         
         
         .add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
         作用：添加一个顶点属性。
         参数解释：
         bgfx::Attrib::Position：属性类型，表示位置坐标。
         3：属性包含的元素数量，这里 3 表示 (x, y, z)。
         bgfx::AttribType::Float：每个元素的数据类型，这里为 32 位浮点数。对应m_x,m_y,m_z
         实际占用：该属性会占用 3 * sizeof(float) = 12 字节，并在布局中自动计算偏移量。
         
         
         .add(bgfx::Attrib::Color0, 4, bgfx::AttribType::Uint8, true)
         作用：添加第二个属性，表示顶点颜色。
         参数解释：
         bgfx::Attrib::Color0：属性类型，表示第一套顶点颜色（通常用于漫反射颜色）。
         4：包含 4 个元素，对应 (r, g, b, a)。
         bgfx::AttribType::Uint8：每个元素是无符号 8 位整数（0~255）。
         true：归一化标志（normalized）。如果为 true，在 shader 中读取时，GPU 会将 0~255 自动映射到 0.0~1.0 范围。这对于颜色非常合适，因为通常我们需要 0.0~1.0 的浮点值，但存储为 Uint8 节省内存。
         内存占用：4 * 1 = 4 字节。
         
         .end()
         作用：结束布局定义，完成计算每个顶点的总大小（stride）以及每个属性的偏移量。
         调用后不能再添加属性。
         */
        ms_layout
            .begin()
            .add(bgfx::Attrib::Position, 3, bgfx::AttribType::Float)
            .add(bgfx::Attrib::Color0, 4, bgfx::AttribType::Uint8,true)
            .end();
    }
    
    static bgfx::VertexLayout ms_layout;
};

// 为 PosColorVertex中的static bgfx::VertexLayout ms_layout;分配内存空间
// 是定义并分配内存给 PosColorVertex 类的静态成员变量 ms_layout。它的语法结构是：
// bgfx::VertexLayout 类型，PosColorVertex 下的 ms_layout，与static bgfx::VertexLayout ms_layout;对应
bgfx::VertexLayout PosColorVertex::ms_layout;


// 2. 填入三角形的 3 个顶点数据（坐标范围在 -1.0 到 1.0 之间）
static PosColorVertex s_triangleVertices[] {
    { 0.0f, 0.5f,  0.0f, 0xff0000ff }, // 顶部：红色 (ABGR: 纯红是 0xff0000ff)
    { 0.5f, -0.5f, 0.0f, 0xff00ff00 }, // 右下：绿色
    {-0.5f, -0.5f, 0.0f, 0xffff0000 },// 左下：蓝色
};

// 顶点索引（走顺时针或逆时针组成三角形）
static const uint16_t s_triangleIndices[] = {
    0,1,2
};

// 🌟 核心工具函数：从你生成的 .bin 文件中读取着色器数据并创建 bgfx 句柄
bgfx::ShaderHandle loadShader(const char* filename) {
    std::ifstream file(filename, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        std::cerr << "【错误】无法打开着色器二进制文件: " << filename << std::endl;
        std::cerr << "请确保您已经通过脚本生成了该文件，并正确配置了工作目录！" << std::endl;
        return BGFX_INVALID_HANDLE;
    }

    std::streamsize size = file.tellg();
    file.seekg(0, std::ios::beg);

    const bgfx::Memory* mem = bgfx::alloc(size + 1);
    if (file.read((char*)mem->data, size)) {
        mem->data[size] = '\0';
        return bgfx::createShader(mem);
    }

    return BGFX_INVALID_HANDLE;
}
int main(){
    std::cout << " app did started..... " << std::endl;
    // 初始化 GLFW
    if (!glfwInit()) {
        std::cout << " glfwInit is faild..... " << std::endl;
        return  -1;
    }
    
    
    // 关键：告诉 GLFW 不要创建 OpenGL 上下文，因为 Mac 上 bgfx 默认会走苹果的 Metal API
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    GLFWwindow *window = glfwCreateWindow(800, 600, "bgfx Triangle Demo", nullptr, nullptr);
    if (!window) {
        std::cout << " glfwCreateWindow is faild..... " << std::endl;
        glfwTerminate();
        return -1;
    }
    
    int fbWidth, fbHeight;
    glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
    
    // 3. 将 Mac 的原生窗口句柄（NSWindow）传递给 bgfx
    bgfx::PlatformData pd;
    pd.nwh = glfwGetCocoaWindow(window);
    //bgfx::setPlatformData(pd);
    
    // 4.初始化 bgfx
    bgfx::Init init;
    init.type = bgfx::RendererType::Metal;// 自动选择当前系统最棒的图形 API（Mac 上会自动选 Metal）
    init.platformData = pd;
    init.resolution.width = fbWidth;
    init.resolution.height = fbHeight;
    init.resolution.reset = BGFX_RESET_VSYNC;
    bgfx::init(init);
    
    // 设置第 0 号视图的清除颜色（这里涂成深灰色：0x303030FF）
    bgfx::setViewClear(0, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, 0x303030FF, 1.0f,0);
    bgfx::setViewRect(0, 0, 0, fbWidth, fbHeight);
    
    // 初始化定点布局布局
    PosColorVertex::init();
    
    // 5. 將内存中的顶点数据提交到 GPU，创建缓存句柄
    bgfx::VertexBufferHandle vbh = bgfx::createVertexBuffer(
          bgfx::makeRef(s_triangleVertices,sizeof(s_triangleVertices)),
          PosColorVertex::ms_layout
    );
    
    bgfx::IndexBufferHandle ibh = bgfx::createIndexBuffer(
          bgfx::makeRef(s_triangleIndices, sizeof(s_triangleIndices))
    );
    
    // 安全地加载由官方工具编译出来的正规二进制句柄
    bgfx::ShaderHandle vsh = loadShader("vs_triangle.bin");
    bgfx::ShaderHandle fsh = loadShader("fs_triangle.bin");
    
    // 编译并链接成 bgfx 渲染程序
    bgfx::ProgramHandle program = bgfx::createProgram(vsh, fsh, true);// true 表示内部会自动销毁 vsh 和 fsh
    
    // 在进入循环前，加两行打印，帮我们在 Xcode 控制台抓出 Shader 到海到底加载成功没有
    std::cout << "【调试】顶点着色器句柄 ID: " << vsh.idx << " (如果是 65535 说明加载失败！)" << std::endl;
    std::cout << "【调试】片段着色器句柄 ID: " << fsh.idx << " (如果是 65535 说明加载失败！)" << std::endl;
    // 6. 渲染主循环
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        
        // 重新获取一次最新的物理像素，防止 Mac 视网膜缩放引起尺寸错位
        glfwGetFramebufferSize(window, &fbWidth, &fbHeight);
        
        // 确保每帧充值视口
        bgfx::setViewRect(0, 0, 0, fbWidth, fbHeight);
        
        // 极其重要：每帧把顶点和索引数据绑死到 0 号 View
        bgfx::setVertexBuffer(0, vbh);
        bgfx::setIndexBuffer(ibh);
        
        // 允许写入 RGB、Alpha，强制双面渲染（防止任何剔除导致的黑屏）
        bgfx::setState(BGFX_STATE_WRITE_RGB | BGFX_STATE_WRITE_A);
        
        // 提交绘制命令到 0 号 View
        bgfx::submit(0, program);
        
        // 执行渲染并交换缓冲区
        bgfx::frame();
    }
    
    // 清理工作
    bgfx::destroy(vbh);
    bgfx::destroy(ibh);
    bgfx::destroy(program);
    bgfx::shutdown();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}




