// ===============================
// BAO GỒM CÁC THƯ VIỆN CẦN THIẾT
// ===============================
#include <GL/glut.h>      // Thư viện GLUT để quản lý cửa sổ, sự kiện và các tiện ích OpenGL
#include <cmath>          // Thư viện toán học C++ (cho các hàm sin, cos, v.v.)
#include <vector>         // Thư viện cho cấu trúc dữ liệu vector (mảng động)
#include <cstdlib>        // Thư viện chuẩn C (cho hàm rand)
#include <ctime>          // Thư viện thời gian (cho việc khởi tạo bộ sinh số ngẫu nhiên)
#include <string>         // Thư viện cho chuỗi ký tự

// Thêm định nghĩa M_PI nếu chưa có (cần cho một số trình biên dịch)
// M_PI là hằng số cho số Pi, dùng để chuyển đổi giữa độ và radian.
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ===============================
// KHAI BÁO TEXTURE SKYBOX VÀ GRASS
// ===============================
#define STB_IMAGE_IMPLEMENTATION // Chỉ thị cho thư viện stb_image để bao gồm phần triển khai
#include "stb_image.h"           // Thư viện một file header để tải hình ảnh

GLuint skyboxTextures[6]; // Mảng để lưu ID của 6 texture cho 6 mặt của skybox
bool skyboxLoaded = false; // Cờ để kiểm tra xem texture đã được tải thành công chưa

// Grass texture
GLuint grassTexture = 0; // ID của grass texture
bool grassTextureLoaded = false; // Cờ kiểm tra grass texture đã được tải chưa

// ===============================
// BIẾN ĐIỀU KHIỂN TRẠNG THÁI MÁY BAY
// ===============================
float planePosX = -90.0f, planePosY = -0.5f, planePosZ = 0.0f; // Vị trí (x, y, z) ban đầu của máy bay
float planeYaw = 0.0f;    // Góc quay quanh trục Y (hướng rẽ trái/phải)
float planePitch = 0.0f;  // Góc quay quanh trục Z (hướng ngóc lên/chúc xuống)
float planeRoll = 0.0f;   // Góc quay quanh trục X (độ nghiêng khi rẽ)
float speed = 0.3;        // Tốc độ di chuyển của máy bay
bool turningLeft = false; // Cờ cho biết máy bay có đang rẽ trái không
bool turningRight = false;// Cờ cho biết máy bay có đang rẽ phải không
int cameraMode = 1;       // Chế độ camera (1: theo sau, 2: buồng lái, v.v.)

// ===============================
// BIẾN ĐỊA HÌNH VÀ CẢNH QUAN
// ===============================
const int TERRAIN_SIZE = 400;           // Kích thước của lưới địa hình (400x400 điểm)
const float TERRAIN_GRID_SCALE = 2.0f;  // Khoảng cách giữa các điểm trong lưới địa hình
std::vector<std::vector<float>> terrainHeights; // Mảng 2D lưu độ cao y của mỗi điểm trên địa hình

// Cấu trúc để lưu thông tin của một cái cây
struct Tree {
    float x, z, y; // Vị trí (x, z) và y là độ cao mặt đất tại vị trí đó
    float scale;   // Tỷ lệ kích thước của cây
};
std::vector<Tree> trees; // Vector lưu trữ tất cả các cây trong cảnh

// Cấu trúc để lưu thông tin của một ngôi nhà
struct House {
    float x, z, y;                // Vị trí (x, z) và y là độ cao mặt đất
    float width, depth, height;   // Kích thước của ngôi nhà
    float r, g, b;                // Màu sắc của ngôi nhà
};
std::vector<House> houses; // Vector lưu trữ tất cả các ngôi nhà

// =================================================================
// KHAI BÁO CÁC HÀM (FUNCTION PROTOTYPES)
// =================================================================
void generateTerrain();
void drawTerrain();
void drawHouse(const House& house);
float getTerrainHeight(float worldX, float worldZ);
void drawRunway();
void plane();
void drawStraightWing();
void loadSkyboxTexture(); // Hàm load texture skybox
void drawSkybox();        // Hàm vẽ skybox
void loadGrassTexture();  // Hàm load grass texture

// =================================================================
// HÀM VẼ CÁNH MÁY BAY DẠNG THẲNG (TAPERED WING)
// =================================================================
void drawStraightWing() {
    // Các hằng số định nghĩa hình dạng của cánh
    const float span = 3.5f;        // Sải cánh (chiều dài từ gốc đến ngọn)
    const float chord = 1.2f;       // Độ rộng của cánh ở gốc
    const float thickness = 0.08f;  // Độ dày của cánh
    const int segments = 20;        // Số đoạn để vẽ cánh, càng nhiều càng mịn

    glBegin(GL_QUADS); // Bắt đầu vẽ các hình tứ giác
    // Vòng lặp để vẽ từng đoạn của cánh
    for (int i = 0; i < segments; ++i) {
        // Tính toán tọa độ z cho đầu và cuối của đoạn hiện tại
        float z1 = ((float)i / segments) * span;
        float z2 = ((float)(i + 1) / segments) * span;
        // Tính toán độ rộng của cánh tại z1 và z2 để tạo hiệu ứng cánh nhỏ dần về phía ngọn
        float chord1 = chord * (1.0f - 0.4f * (z1 / span));
        float chord2 = chord * (1.0f - 0.4f * (z2 / span));
        // Tính tọa độ x cho cạnh trước và cạnh sau của cánh tại z1 và z2
        float x_front1 = -chord1 / 2.0f;
        float x_back1 = chord1 / 2.0f;
        float x_front2 = -chord2 / 2.0f;
        float x_back2 = chord2 / 2.0f;

        // Vẽ mặt trên của đoạn cánh
        glNormal3f(0.0f, 1.0f, 0.0f); // Vector pháp tuyến hướng lên trên, cho việc chiếu sáng
        glVertex3f(x_back1, 0.0f, z1);
        glVertex3f(x_front1, 0.0f, z1);
        glVertex3f(x_front2, 0.0f, z2);
        glVertex3f(x_back2, 0.0f, z2);

        // Vẽ mặt dưới của đoạn cánh
        glNormal3f(0.0f, -1.0f, 0.0f); // Vector pháp tuyến hướng xuống dưới
        glVertex3f(x_back1, -thickness, z1);
        glVertex3f(x_front1, -thickness, z1);
        glVertex3f(x_front2, -thickness, z2);
        glVertex3f(x_back2, -thickness, z2);

        // Vẽ cạnh trước của đoạn cánh
        glNormal3f(-1.0f, 0.0f, 0.0f); // Vector pháp tuyến hướng về phía trước
        glVertex3f(x_front1, 0.0f, z1);
        glVertex3f(x_front1, -thickness, z1);
        glVertex3f(x_front2, -thickness, z2);
        glVertex3f(x_front2, 0.0f, z2);

        // Vẽ cạnh sau của đoạn cánh
        glNormal3f(1.0f, 0.0f, 0.0f); // Vector pháp tuyến hướng về phía sau
        glVertex3f(x_back1, 0.0f, z1);
        glVertex3f(x_back1, -thickness, z1);
        glVertex3f(x_back2, -thickness, z2);
        glVertex3f(x_back2, 0.0f, z2);
    }
    glEnd(); // Kết thúc vẽ
}

// =================================================================
// HÀM TẢI TEXTURE CHO SKYBOX TỪ MỘT ẢNH "HORIZONTAL CROSS"
// =================================================================
void loadSkyboxTexture() {
    int width, height, channels;
    // Tải dữ liệu hình ảnh từ file bằng thư viện stb_image
    // Sử dụng file anyrgb.com.png có sẵn trong thư mục textures
    unsigned char* data = stbi_load("D:/Apps/codeblock/file/VNAirline/textures/textures/anyrgb.com.png", &width, &height, &channels, 3);

    if (!data) {
        printf("Không thể load texture skybox!\n");
        return;
    }

    // Ảnh skybox là một ảnh "horizontal cross" (chữ thập ngang).
    // Bố cục: 4 cột và 3 hàng.
    //       [Top]
    // [Right][Front][Back][Left]
    //      [Down]
    // Tính toán kích thước của mỗi mặt texture (mỗi ô vuông trong ảnh)
    int faceSize = width / 4;
    int faceHeight = height / 3;

    // Tạo 6 đối tượng texture trong OpenGL
    glGenTextures(6, skyboxTextures);

    // --- Tách và tạo texture cho từng mặt ---

    // Mặt phải (Right) - Vị trí (0, 1) trong lưới 4x3
    glBindTexture(GL_TEXTURE_2D, skyboxTextures[0]);
    unsigned char* rightFace = new unsigned char[faceSize * faceHeight * 3];
    for (int y = 0; y < faceHeight; y++) {
        for (int x = 0; x < faceSize; x++) {
            int srcX = x;                     // Cột 0
            int srcY = y + faceHeight;        // Hàng 1 (hàng giữa)
            int srcIndex = (srcY * width + srcX) * 3; // Index trong ảnh gốc
            int dstIndex = (y * faceSize + x) * 3;    // Index trong buffer mặt phải
            // Sao chép 3 byte màu (R, G, B)
            rightFace[dstIndex] = data[srcIndex];
            rightFace[dstIndex + 1] = data[srcIndex + 1];
            rightFace[dstIndex + 2] = data[srcIndex + 2];
        }
    }
    // Gửi dữ liệu pixel của mặt phải vào texture OpenGL
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, faceSize, faceHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, rightFace);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR); // Thiết lập bộ lọc cho thu nhỏ
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR); // Thiết lập bộ lọc cho phóng to
    delete[] rightFace; // Giải phóng bộ nhớ đệm

    // Mặt trái (Left) - Vị trí (3, 1)
    glBindTexture(GL_TEXTURE_2D, skyboxTextures[1]);
    unsigned char* leftFace = new unsigned char[faceSize * faceHeight * 3];
    for (int y = 0; y < faceHeight; y++) {
        for (int x = 0; x < faceSize; x++) {
            int srcX = x + faceSize * 3; // Cột 3
            int srcY = y + faceHeight;   // Hàng 1
            int srcIndex = (srcY * width + srcX) * 3;
            int dstIndex = (y * faceSize + x) * 3;
            leftFace[dstIndex] = data[srcIndex];
            leftFace[dstIndex + 1] = data[srcIndex + 1];
            leftFace[dstIndex + 2] = data[srcIndex + 2];
        }
    }
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, faceSize, faceHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, leftFace);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    delete[] leftFace;

    // Mặt trên (Up) - Vị trí (1, 0)
    glBindTexture(GL_TEXTURE_2D, skyboxTextures[2]);
    unsigned char* upFace = new unsigned char[faceSize * faceHeight * 3];
    for (int y = 0; y < faceHeight; y++) {
        for (int x = 0; x < faceSize; x++) {
            int srcX = x + faceSize; // Cột 1
            int srcY = y;            // Hàng 0
            int srcIndex = (srcY * width + srcX) * 3;
            int dstIndex = (y * faceSize + x) * 3;
            upFace[dstIndex] = data[srcIndex];
            upFace[dstIndex + 1] = data[srcIndex + 1];
            upFace[dstIndex + 2] = data[srcIndex + 2];
        }
    }
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, faceSize, faceHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, upFace);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    delete[] upFace;

    // Mặt dưới (Down) - Vị trí (1, 2)
    glBindTexture(GL_TEXTURE_2D, skyboxTextures[3]);
    unsigned char* downFace = new unsigned char[faceSize * faceHeight * 3];
    for (int y = 0; y < faceHeight; y++) {
        for (int x = 0; x < faceSize; x++) {
            int srcX = x + faceSize;     // Cột 1
            int srcY = y + faceHeight * 2; // Hàng 2
            int srcIndex = (srcY * width + srcX) * 3;
            int dstIndex = (y * faceSize + x) * 3;
            downFace[dstIndex] = data[srcIndex];
            downFace[dstIndex + 1] = data[srcIndex + 1];
            downFace[dstIndex + 2] = data[srcIndex + 2];
        }
    }
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, faceSize, faceHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, downFace);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    delete[] downFace;

    // Mặt trước (Front) - Vị trí (1, 1)
    glBindTexture(GL_TEXTURE_2D, skyboxTextures[4]);
    unsigned char* frontFace = new unsigned char[faceSize * faceHeight * 3];
    for (int y = 0; y < faceHeight; y++) {
        for (int x = 0; x < faceSize; x++) {
            int srcX = x + faceSize;   // Cột 1
            int srcY = y + faceHeight; // Hàng 1
            int srcIndex = (srcY * width + srcX) * 3;
            int dstIndex = (y * faceSize + x) * 3;
            frontFace[dstIndex] = data[srcIndex];
            frontFace[dstIndex + 1] = data[srcIndex + 1];
            frontFace[dstIndex + 2] = data[srcIndex + 2];
        }
    }
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, faceSize, faceHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, frontFace);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    delete[] frontFace;

    // Mặt sau (Back) - Vị trí (2, 1)
    glBindTexture(GL_TEXTURE_2D, skyboxTextures[5]);
    unsigned char* backFace = new unsigned char[faceSize * faceHeight * 3];
    for (int y = 0; y < faceHeight; y++) {
        for (int x = 0; x < faceSize; x++) {
            int srcX = x + faceSize * 2; // Cột 2
            int srcY = y + faceHeight;   // Hàng 1
            int srcIndex = (srcY * width + srcX) * 3;
            int dstIndex = (y * faceSize + x) * 3;
            backFace[dstIndex] = data[srcIndex];
            backFace[dstIndex + 1] = data[srcIndex + 1];
            backFace[dstIndex + 2] = data[srcIndex + 2];
        }
    }
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, faceSize, faceHeight, 0, GL_RGB, GL_UNSIGNED_BYTE, backFace);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    delete[] backFace;

    // Giải phóng bộ nhớ của ảnh gốc đã tải
    stbi_image_free(data);
    skyboxLoaded = true; // Đặt cờ báo hiệu đã tải xong
    printf("Skybox texture loaded successfully!\n");
}

// =================================================================
// HÀM TẢI GRASS TEXTURE
// =================================================================
void loadGrassTexture() {
    int width, height, channels;
    // Tải grass texture từ file (sử dụng phiên bản sáng hơn)
    unsigned char* data = stbi_load("D:/Apps/codeblock/file/VNAirline/textures/textures/grass.png", &width, &height, &channels, 3);

    if (!data) {
        printf("Không thể load grass texture!\n");
        return;
    }

    // Tạo texture object
    glGenTextures(1, &grassTexture);
    glBindTexture(GL_TEXTURE_2D, grassTexture);

    // Gửi dữ liệu pixel vào texture
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data);

    // Thiết lập các tham số texture
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    // Tạo mipmaps để cải thiện hiệu suất
    gluBuild2DMipmaps(GL_TEXTURE_2D, GL_RGB, width, height, GL_RGB, GL_UNSIGNED_BYTE, data);

    // Giải phóng bộ nhớ
    stbi_image_free(data);
    grassTextureLoaded = true;
    printf("Grass texture loaded successfully!\n");
}


// =================================================================
// HÀM VẼ SKYBOX (HỘP BẦU TRỜI)
// =================================================================
void drawSkybox() {
    if (!skyboxLoaded) return; // Nếu texture chưa được tải thì không vẽ

    glPushMatrix(); // Lưu ma trận model-view hiện tại
    // Thiết lập trạng thái OpenGL để vẽ skybox
    glEnable(GL_TEXTURE_2D);       // Bật tính năng texture mapping
    glDisable(GL_LIGHTING);      // Tắt ánh sáng để skybox không bị ảnh hưởng bởi nguồn sáng trong cảnh
    glDisable(GL_DEPTH_TEST);      // Tắt kiểm tra chiều sâu để skybox luôn được vẽ phía sau mọi vật thể
    glDisable(GL_COLOR_MATERIAL);  // Tắt color material để màu của texture không bị ảnh hưởng
    glColor3f(1.0f, 1.0f, 1.0f); // Đặt màu về trắng để texture hiển thị đúng màu gốc

    float size = 200.0f; // Kích thước của skybox, đủ lớn để bao quanh toàn bộ cảnh

    // Vẽ 6 mặt của khối lập phương và áp texture tương ứng
    // Tọa độ texture (glTexCoord2f) ánh xạ các góc của texture (0,0 -> 1,1) vào các đỉnh của tứ giác (glVertex3f)

    // Mặt phải (Right, +X)
    glBindTexture(GL_TEXTURE_2D, skyboxTextures[0]);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(size, -size, -size);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(size, -size, size);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(size, size, size);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(size, size, -size);
    glEnd();

    // Mặt trái (Left, -X)
    glBindTexture(GL_TEXTURE_2D, skyboxTextures[1]);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-size, -size, size);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(-size, -size, -size);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(-size, size, -size);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-size, size, size);
    glEnd();

    // Mặt trên (Up, +Y)
    glBindTexture(GL_TEXTURE_2D, skyboxTextures[2]);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-size, size, -size);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(size, size, -size);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(size, size, size);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-size, size, size);
    glEnd();

    // Mặt dưới (Down, -Y)
    glBindTexture(GL_TEXTURE_2D, skyboxTextures[3]);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-size, -size, size);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(size, -size, size);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(size, -size, -size);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-size, -size, -size);
    glEnd();

    // Mặt trước (Front, +Z)
    glBindTexture(GL_TEXTURE_2D, skyboxTextures[4]);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(-size, -size, size);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(size, -size, size);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(size, size, size);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(-size, size, size);
    glEnd();

    // Mặt sau (Back, -Z)
    glBindTexture(GL_TEXTURE_2D, skyboxTextures[5]);
    glBegin(GL_QUADS);
    glTexCoord2f(0.0f, 0.0f); glVertex3f(size, -size, -size);
    glTexCoord2f(1.0f, 0.0f); glVertex3f(-size, -size, -size);
    glTexCoord2f(1.0f, 1.0f); glVertex3f(-size, size, -size);
    glTexCoord2f(0.0f, 1.0f); glVertex3f(size, size, -size);
    glEnd();

    // Khôi phục lại các trạng thái OpenGL đã thay đổi
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_COLOR_MATERIAL);
    glDisable(GL_TEXTURE_2D);
    glPopMatrix(); // Khôi phục ma trận model-view
}

// =================================================================
// HÀM VẼ MÁY BAY (SỬ DỤNG MÔ HÌNH HIERARCHICAL)
// =================================================================
void plane() {
    // glPushMatrix/glPopMatrix được dùng để cô lập các phép biến đổi (di chuyển, quay, co giãn)
    // cho từng bộ phận của máy bay, tránh ảnh hưởng lẫn nhau.
    glPushMatrix();

    // Thân máy bay (Màu trắng)
    glColor3f(1.0f, 1.0f, 1.0f);
    glPushMatrix();
    glScalef(3, 0.4, 0.5); // Co giãn hình cầu để tạo thân dài và dẹt
    glutSolidSphere(1, 30, 30); // Vẽ thân bằng một hình cầu đặc
    glPopMatrix();

    // Buồng lái (Màu đen)
    glColor3f(0.1f, 0.1f, 0.1f);
    glPushMatrix();
    glTranslatef(1.7, 0.1, 0); // Di chuyển ra phía trước và lên trên
    glScalef(1.5, 0.7, 0.8);   // Co giãn
    glRotatef(40, 0, 1, 0);      // Quay để tạo hình dáng khí động học
    glutSolidSphere(0.45, 30, 30);
    glPopMatrix();

    // Cánh chính (Màu xanh) - Vẽ 2 bên
    glColor3f(0.2f, 0.2f, 0.8f);
    // Cánh phải
    glPushMatrix();
    glTranslatef(0.3, 0.0, 0.2); // Dịch chuyển ra khỏi thân
    drawStraightWing();          // Gọi hàm vẽ cánh
    glPopMatrix();
    // Cánh trái
    glPushMatrix();
    glTranslatef(0.3, 0.0, -0.2); // Dịch chuyển ra khỏi thân
    glRotatef(180, 0, 1, 0);      // Quay 180 độ để tạo cánh đối xứng
    drawStraightWing();
    glPopMatrix();

    // Động cơ (Màu xám) - Vẽ 4 động cơ
    glColor3f(0.45f, 0.45f, 0.45f);
    float offsetZs[] = {2.0f, 1.0f, -1.0f, -2.0f}; // Vị trí Z của các động cơ dưới cánh
    for (int i = 0; i < 4; ++i) {
        float offsetZ = offsetZs[i];
        glPushMatrix();
        glTranslatef(0.0f, -0.3f, offsetZ); // Dịch chuyển đến vị trí dưới cánh
        glRotatef(90, 0, 1, 0);             // Quay 90 độ để động cơ hướng về phía trước
        GLUquadric* cyl = gluNewQuadric();
        // Vỏ động cơ (hình trụ)
        gluCylinder(cyl, 0.15, 0.15, 0.7, 20, 20);
        // Nắp sau (hình đĩa)
        gluDisk(cyl, 0, 0.15, 20, 1);
        // Nắp trước (hình đĩa)
        glPushMatrix();
        glTranslatef(0.0f, 0.0f, 0.7f);
        gluDisk(cyl, 0, 0.15, 20, 1);
        glPopMatrix();
        gluDeleteQuadric(cyl); // Giải phóng đối tượng quadric
        glPopMatrix();
    }

    // Cánh đuôi ngang (Màu xanh)
    glColor3f(0.2f, 0.2f, 0.8f);
    glPushMatrix();
    glTranslatef(-2.8, 0, 0); // Dịch ra phía đuôi máy bay
    glScalef(0.8, 0.5, 0.3);
    // Cánh đuôi ngang bên phải
    glPushMatrix();
    glTranslatef(0.4, 0, 1.5);
    glRotatef(-30, 0, 1, 0);
    glScalef(0.7, 0.1, 3);
    glRotatef(10, 0, 1, 0);
    glutSolidCube(1);
    glPopMatrix();
    // Cánh đuôi ngang bên trái
    glPushMatrix();
    glTranslatef(0.4, 0, -1.5);
    glRotatef(30, 0, 1, 0);
    glScalef(0.7, 0.1, 3);
    glRotatef(-10, 0, 1, 0);
    glutSolidCube(1);
    glPopMatrix();
    glPopMatrix();

    // Cánh đuôi đứng (Màu xanh)
    glPushMatrix();
    glTranslatef(-2.7, 0.5, 0);  // Dịch ra phía đuôi và lên trên
    glColor3f(0.2f, 0.2f, 0.8f);
    glRotatef(45, 0, 0, 1);      // Nghiêng về sau
    glScalef(0.8, 2, 0.1);       // Co giãn thành hình dẹt và cao
    glRotatef(-20, 0, 0, 1);
    glutSolidCube(0.5);
    glPopMatrix();

    glPopMatrix(); // Kết thúc khối biến đổi của toàn bộ máy bay
}


// =================================================================
// HÀM VẼ ĐƯỜNG BĂNG SÂN BAY
// =================================================================
void drawRunway() {
    // glPushAttrib/glPopAttrib lưu và khôi phục các trạng thái OpenGL (ở đây là lighting và enable bits)
    glPushAttrib(GL_ENABLE_BIT | GL_LIGHTING_BIT);
    glEnable(GL_NORMALIZE);       // Chuẩn hóa vector pháp tuyến, quan trọng khi có co giãn
    glDisable(GL_COLOR_MATERIAL); // Tắt ColorMaterial để sử dụng glMaterialfv

    // Thiết lập vật liệu cho đường băng (màu xám, ít phản chiếu)
    GLfloat runway_diffuse[] = { 0.4f, 0.4f, 0.4f, 1.0f };
    GLfloat runway_specular[] = { 0.1f, 0.1f, 0.1f, 1.0f };
    GLfloat runway_shininess[] = { 5.0f };
    glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, runway_diffuse);
    glMaterialfv(GL_FRONT, GL_SPECULAR, runway_specular);
    glMaterialfv(GL_FRONT, GL_SHININESS, runway_shininess);

    // Vẽ phần đường băng chính (khối hộp dẹt)
    glPushMatrix();
    glTranslatef(0.0f, -0.99f, 0.0f); // Đặt ngay trên mặt đất
    glScalef(200.0f, 0.01f, 10.0f); // Kéo dài và làm dẹt khối hộp
    glutSolidCube(1.0);
    glPopMatrix();

    // Thiết lập vật liệu cho các vạch kẻ (màu trắng)
    GLfloat stripe_diffuse[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, stripe_diffuse);
    // Vòng lặp vẽ các vạch kẻ trắng dọc đường băng
    for (float i = -95.0f; i < 100.0f; i += 10.0f) {
        glPushMatrix();
        glTranslatef(i, -0.98f, 0.0f); // Đặt ngay trên đường băng
        glScalef(5.0f, 0.01f, 0.2f);
        glutSolidCube(1.0);
        glPopMatrix();
    }
    glPopAttrib(); // Khôi phục lại các trạng thái đã lưu
    glEnable(GL_COLOR_MATERIAL); // Bật lại ColorMaterial cho các đối tượng khác
}

// =================================================================
// HÀM VẼ CẢNH QUAN
// =================================================================

// Hàm vẽ một ngôi nhà
void drawHouse(const House& house) {
    glPushMatrix();
    // Di chuyển đến vị trí của ngôi nhà
    glTranslatef(house.x, house.y, house.z);

    // Vẽ thân nhà
    glColor3f(house.r, house.g, house.b); // Đặt màu cho thân nhà
    glPushMatrix();
    glTranslatef(0, house.height / 2.0f, 0); // Dịch chuyển tâm khối hộp lên
    glScalef(house.width, house.height, house.depth); // Co giãn theo kích thước nhà
    glutSolidCube(1.0);
    glPopMatrix();

    // Vẽ mái nhà
    glColor3f(0.5f, 0.2f, 0.1f); // Màu mái nhà (nâu)
    float roofHeight = house.height * 0.5f;
    float roofOverhang = 0.5f; // Độ chìa ra của mái
    // Vẽ hai mặt tam giác ở đầu hồi
    glBegin(GL_TRIANGLES);
        // Mặt trước
        glVertex3f(-house.width/2 - roofOverhang, house.height, -house.depth/2 - roofOverhang);
        glVertex3f( house.width/2 + roofOverhang, house.height, -house.depth/2 - roofOverhang);
        glVertex3f(0, house.height + roofHeight, -house.depth/2);
        // Mặt sau
        glVertex3f(-house.width/2 - roofOverhang, house.height, house.depth/2 + roofOverhang);
        glVertex3f( house.width/2 + roofOverhang, house.height, house.depth/2 + roofOverhang);
        glVertex3f(0, house.height + roofHeight, house.depth/2);
    glEnd();
    // Vẽ hai mặt tứ giác của mái
    glBegin(GL_QUADS);
        // Mái trái
        glVertex3f(-house.width/2 - roofOverhang, house.height, -house.depth/2 - roofOverhang);
        glVertex3f(0, house.height + roofHeight, -house.depth/2);
        glVertex3f(0, house.height + roofHeight,  house.depth/2);
        glVertex3f(-house.width/2 - roofOverhang, house.height,  house.depth/2 + roofOverhang);
        // Mái phải
        glVertex3f(house.width/2 + roofOverhang, house.height, -house.depth/2 - roofOverhang);
        glVertex3f(0, house.height + roofHeight, -house.depth/2);
        glVertex3f(0, house.height + roofHeight,  house.depth/2);
        glVertex3f(house.width/2 + roofOverhang, house.height,  house.depth/2 + roofOverhang);
    glEnd();
    glPopMatrix();
}

// Hàm vẽ địa hình
void drawTerrain() {
    glDisable(GL_COLOR_MATERIAL); // Tắt color material để dùng glMaterial

    // Bật texture mapping nếu grass texture đã được tải
    if (grassTextureLoaded) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, grassTexture);
    }

    // Vẽ địa hình bằng các dải tam giác (Triangle Strip) để tăng hiệu suất
    for (int i = 0; i < TERRAIN_SIZE - 1; ++i) {
        glBegin(GL_TRIANGLE_STRIP);
        for (int j = 0; j < TERRAIN_SIZE; ++j) {
            // Vẽ 2 đỉnh cùng lúc để tạo thành dải tam giác
            for (int k = 0; k < 2; ++k) {
                int ci = i + k;
                // Chuyển từ tọa độ lưới sang tọa độ thế giới
                float x = (ci - TERRAIN_SIZE / 2.0f) * TERRAIN_GRID_SCALE;
                float z = (j - TERRAIN_SIZE / 2.0f) * TERRAIN_GRID_SCALE;
                float y = terrainHeights[ci][j];

                // Tính tọa độ texture dựa trên vị trí thế giới
                float texS = (x + 200.0f) / 400.0f * 10.0f; // Lặp lại texture 10 lần
                float texT = (z + 200.0f) / 400.0f * 10.0f;

                // Đặt tọa độ texture
                if (grassTextureLoaded) {
                    glTexCoord2f(texS, texT);
                }

                // Đặt màu vật liệu dựa trên độ cao (chỉ áp dụng khi không có texture)
                if (!grassTextureLoaded) {
                    GLfloat mat_diffuse[4];
                    if (y < 2.0f) { // Cỏ xanh
                        mat_diffuse[0] = 0.2f; mat_diffuse[1] = 0.6f; mat_diffuse[2] = 0.2f;
                    } else if (y < 7.0f) { // Đất
                        mat_diffuse[0] = 0.4f; mat_diffuse[1] = 0.5f; mat_diffuse[2] = 0.2f;
                    } else { // Đá
                        mat_diffuse[0] = 0.6f; mat_diffuse[1] = 0.6f; mat_diffuse[2] = 0.6f;
                    }
                    mat_diffuse[3] = 1.0f; // Alpha
                    glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, mat_diffuse);
                }

                glNormal3f(0.0f, 1.0f, 0.0f); // Giả định pháp tuyến hướng lên (để đơn giản)
                glVertex3f(x, y, z); // Xác định đỉnh
            }
        }
        glEnd();
    }

    // Tắt texture mapping và khôi phục trạng thái
    if (grassTextureLoaded) {
        glDisable(GL_TEXTURE_2D);
        glDisable(GL_BLEND);
    }
    glEnable(GL_COLOR_MATERIAL); // Bật lại color material
}


// =================================================================
// CẬP NHẬT VỊ TRÍ VÀ HƯỚNG CỦA MÁY BAY
// =================================================================
void updatePlanePosition() {
    // Chuyển đổi góc từ độ sang radian để dùng trong các hàm lượng giác
    float radYaw = planeYaw * M_PI / 180.0f;
    float radPitch = planePitch * M_PI / 180.0f;

    // Tính vector hướng di chuyển của máy bay dựa trên góc Yaw và Pitch
    float dirX = cos(radPitch) * cos(radYaw);
    float dirY = sin(radPitch);
    float dirZ = cos(radPitch) * sin(radYaw);

    // Cập nhật vị trí mới của máy bay
    planePosX += dirX * speed;
    planePosY += dirY * speed;
    planePosZ += dirZ * speed;

    // Các hằng số điều khiển việc rẽ
    const float yawSpeed = 0.6f;   // Tốc độ quay (rẽ)
    const float rollSpeed = 0.5f;  // Tốc độ nghiêng cánh
    const float rollLimit = 20.0f; // Góc nghiêng tối đa

    // Xử lý khi người dùng nhấn phím rẽ trái/phải
    if (turningLeft) {
        planeYaw += yawSpeed; // Tăng góc yaw để rẽ trái
        if (planeRoll < rollLimit) planeRoll += rollSpeed; // Nghiêng cánh sang trái
    } else if (turningRight) {
        planeYaw -= yawSpeed; // Giảm góc yaw để rẽ phải
        if (planeRoll > -rollLimit) planeRoll -= rollSpeed; // Nghiêng cánh sang phải
    } else {
        // Tự động đưa cánh về trạng thái cân bằng khi không rẽ
        if (planeRoll > 0.2f) planeRoll -= rollSpeed;
        else if (planeRoll < -0.2f) planeRoll += rollSpeed;
        else planeRoll = 0.0f;
    }
}

// =================================================================
// HÀM VẼ CHÍNH (CALLBACK CHO GLUT)
// =================================================================
void display() {
    // Xóa bộ đệm màu và bộ đệm chiều sâu trước khi vẽ khung hình mới
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glLoadIdentity(); // Reset ma trận model-view

    // Thiết lập camera
    float camX, camY, camZ;
    float radYaw = planeYaw * M_PI / 180.0f; // Góc yaw của máy bay (radian)
    // Chọn vị trí camera dựa trên cameraMode
    switch (cameraMode) {
        case 1: // Camera theo sau, góc nhìn thứ 3
            camX = planePosX - 12.0f * cos(radYaw); camY = planePosY + 4.0f; camZ = planePosZ - 12.0f * sin(radYaw);
            break;
        case 2: // Camera từ buồng lái (góc nhìn thứ nhất)
            camX = planePosX + 1.5f * cos(radYaw); camY = planePosY + 0.5f; camZ = planePosZ + 1.5f * sin(radYaw);
            break;
        case 3: // Camera theo sau, xa hơn
            camX = planePosX - 25.0f * cos(radYaw); camY = planePosY + 8.0f; camZ = planePosZ - 25.0f * sin(radYaw);
            break;
        case 4: // Camera từ trên cao nhìn xuống
            camX = planePosX; camY = planePosY + 40.0f; camZ = planePosZ + 0.1f;
            break;
    }
    // Đặt camera nhìn vào máy bay
    // gluLookAt(vị trí camera, điểm nhìn, vector hướng lên)
    gluLookAt(camX, camY, camZ, planePosX, planePosY, planePosZ, 0, 1, 0);

    // ---- Bắt đầu vẽ các đối tượng trong cảnh ----
    // Thứ tự vẽ rất quan trọng: từ sau ra trước, từ lớn đến nhỏ

    // 1. Vẽ skybox trước tiên
    drawSkybox();

    // 2. Vẽ địa hình và cảnh quan
    drawTerrain();

    // 3. Vẽ sân bay (chỉ còn đường băng)
    drawRunway();

    // 4. Vẽ cây cối
    for (const auto& tree : trees) {
        glPushMatrix();
        glTranslatef(tree.x, tree.y, tree.z); // Di chuyển đến vị trí cây
        glScalef(tree.scale, tree.scale, tree.scale); // Co giãn cây
        // Thân cây (hình trụ)
        glColor3f(0.4f, 0.2f, 0.1f);
        glPushMatrix();
        glRotatef(-90, 1, 0, 0); // Xoay hình trụ để nó đứng thẳng
        GLUquadric* trunk = gluNewQuadric();
        gluCylinder(trunk, 0.2, 0.2, 2.5, 8, 3);
        gluDeleteQuadric(trunk);
        glPopMatrix();
        // Tán lá (hình cầu)
        glPushMatrix();
        glColor3f(0.0f, 0.6f, 0.0f);
        glTranslatef(0.0f, 2.5f, 0.0f); // Đặt tán lá lên trên thân cây
        glutSolidSphere(1.2, 10, 10);
        glPopMatrix();
        glPopMatrix();
    }

    // 5. Vẽ nhà cửa
    for (const House& h : houses) {
        drawHouse(h);
    }

    // 6. Vẽ máy bay (sau cùng để nó ở phía trước các vật thể khác)
    glPushMatrix();
    // Áp dụng các phép biến đổi để đặt máy bay vào đúng vị trí và hướng
    glTranslatef(planePosX, planePosY, planePosZ);
    glRotatef(-planeYaw, 0, 1, 0);   // Quay theo hướng rẽ
    glRotatef(planePitch, 0, 0, 1); // Quay lên/xuống
    glRotatef(planeRoll, 1, 0, 0);   // Nghiêng cánh
    plane(); // Gọi hàm vẽ chi tiết máy bay
    glPopMatrix();

    // Hoán đổi bộ đệm trước và sau để hiển thị khung hình vừa vẽ
    glutSwapBuffers();
}

// =================================================================
// CÁC HÀM TIỆN ÍCH VÀ CALLBACK CỦA GLUT
// =================================================================

// Hàm được gọi khi cửa sổ thay đổi kích thước
void reshape(int w, int h) {
    if (h == 0) h = 1; // Tránh chia cho 0
    glViewport(0, 0, w, h); // Thiết lập vùng nhìn bằng kích thước cửa sổ

    // Chuyển sang ma trận chiếu (projection matrix)
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity(); // Reset ma trận
    // Thiết lập phép chiếu phối cảnh (perspective projection)
    // gluPerspective(góc nhìn, tỷ lệ khung hình, khoảng cách gần, khoảng cách xa)
    gluPerspective(45.0, (float)w / (float)h, 1.0, 500.0);

    // Chuyển về lại ma trận model-view
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// Hàm được gọi khi chương trình rảnh rỗi (không có sự kiện nào)
void idle() {
    updatePlanePosition(); // Cập nhật vị trí máy bay để tạo chuyển động
    glutPostRedisplay();   // Yêu cầu GLUT vẽ lại màn hình
}

// Hàm xử lý sự kiện nhấn các phím đặc biệt (mũi tên, F1, v.v.)
void specialKeys(int key, int x, int y) {
    switch (key) {
        case GLUT_KEY_LEFT:  turningLeft = true; break;  // Bắt đầu rẽ trái
        case GLUT_KEY_RIGHT: turningRight = true; break; // Bắt đầu rẽ phải
        case GLUT_KEY_UP:    // Ngóc đầu máy bay lên
            planePitch += 1.0f;
            if (planePitch > 45) planePitch = 45; // Giới hạn góc ngóc
            break;
        case GLUT_KEY_DOWN:  // Chúc đầu máy bay xuống
            planePitch -= 1.0f;
            if (planePitch < -45) planePitch = -45; // Giới hạn góc chúc
            break;
    }
}

// Hàm xử lý sự kiện nhả các phím đặc biệt
void specialKeyUp(int key, int x, int y) {
    if (key == GLUT_KEY_LEFT)  turningLeft = false;  // Dừng rẽ trái
    if (key == GLUT_KEY_RIGHT) turningRight = false; // Dừng rẽ phải
}

// Hàm xử lý sự kiện nhấn các phím thường (ký tự)
void keyboard(unsigned char key, int x, int y) {
    // Thay đổi camera mode bằng các phím số '1' đến '4'
    if (key >= '1' && key <= '4') cameraMode = key - '0';


}

// Hàm lấy độ cao của địa hình tại một điểm (x, z) trong không gian thế giới
// Sử dụng phép nội suy song tuyến tính (bilinear interpolation) để có độ cao mượt mà
float getTerrainHeight(float worldX, float worldZ) {
    // Chuyển tọa độ thế giới sang tọa độ lưới
    float gridX = worldX / TERRAIN_GRID_SCALE + TERRAIN_SIZE / 2.0f;
    float gridZ = worldZ / TERRAIN_GRID_SCALE + TERRAIN_SIZE / 2.0f;
    // Lấy tọa độ nguyên của ô lưới gần nhất
    int x0 = static_cast<int>(gridX);
    int z0 = static_cast<int>(gridZ);

    // Nếu vị trí nằm ngoài địa hình, trả về giá trị an toàn
    if (x0 < 0 || x0 >= TERRAIN_SIZE - 1 || z0 < 0 || z0 >= TERRAIN_SIZE - 1) return -1.0f;

    // Tính phần thập phân, dùng cho nội suy
    float tx = gridX - x0;
    float tz = gridZ - z0;
    // Lấy độ cao của 4 đỉnh của ô lưới chứa điểm đang xét
    float h00 = terrainHeights[x0][z0];
    float h10 = terrainHeights[x0 + 1][z0];
    float h01 = terrainHeights[x0][z0 + 1];
    float h11 = terrainHeights[x0 + 1][z0 + 1];

    // Nội suy theo trục X
    float h_interp_z1 = (1 - tx) * h00 + tx * h10;
    float h_interp_z2 = (1 - tx) * h01 + tx * h11;
    // Nội suy theo trục Z từ kết quả trên để ra độ cao cuối cùng
    return (1 - tz) * h_interp_z1 + tz * h_interp_z2;
}

// Hàm tạo dữ liệu địa hình một cách ngẫu nhiên có quy luật
void generateTerrain() {
    terrainHeights.resize(TERRAIN_SIZE, std::vector<float>(TERRAIN_SIZE));
    for (int i = 0; i < TERRAIN_SIZE; ++i) {
        for (int j = 0; j < TERRAIN_SIZE; ++j) {
            float x = (float)i - TERRAIN_SIZE / 2.0f;
            float z = (float)j - TERRAIN_SIZE / 2.0f;
            // Sử dụng kết hợp các hàm sin/cos để tạo ra các ngọn đồi và thung lũng
            float height = sin(x * 0.05f) * cos(z * 0.03f) * 8.0f;
            height += sin(x * 0.1f) * 3.0f - 1.0f;

            // Làm phẳng một khu vực ở giữa để đặt sân bay
            float worldX = x * TERRAIN_GRID_SCALE;
            float worldZ = z * TERRAIN_GRID_SCALE;
            if (worldX > -110 && worldX < 110 && worldZ > -50 && worldZ < 50) {
                 height = -1.0f; // Độ cao thấp và bằng phẳng
            }
            terrainHeights[i][j] = height;
        }
    }
}

// Hàm khởi tạo các thiết lập ban đầu của OpenGL và của cảnh
void init() {
    // Thiết lập màu nền (màu trời)
    glClearColor(0.7f, 0.85f, 1.0f, 1.0f);
    glEnable(GL_DEPTH_TEST); // Bật kiểm tra chiều sâu để các vật thể che khuất nhau đúng
    glEnable(GL_LIGHTING);   // Bật hệ thống chiếu sáng
    glEnable(GL_LIGHT0);     // Bật nguồn sáng số 0
    glEnable(GL_COLOR_MATERIAL); // Cho phép glColor thay đổi thuộc tính vật liệu
    glColorMaterial(GL_FRONT, GL_AMBIENT_AND_DIFFUSE); // Chỉ định rằng glColor sẽ ảnh hưởng đến màu ambient và diffuse

    // Thiết lập nguồn sáng
    GLfloat light_position[] = { 10.0f, 100.0f, 10.0f, 0.0f }; // Vị trí (ánh sáng mặt trời, w=0)
    GLfloat light_ambient[]  = { 0.3f, 0.3f, 0.3f, 1.0f }; // Ánh sáng môi trường
    GLfloat light_diffuse[]  = { 0.9f, 0.9f, 0.9f, 1.0f }; // Ánh sáng khuếch tán (màu chính)
    GLfloat light_specular[] = { 0.5f, 0.5f, 0.5f, 1.0f }; // Ánh sáng phản chiếu (tạo đốm sáng)
    glLightfv(GL_LIGHT0, GL_POSITION, light_position);
    glLightfv(GL_LIGHT0, GL_AMBIENT,  light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE,  light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light_specular);

    // Tải texture cho skybox và grass
    loadSkyboxTexture();
    loadGrassTexture();

    // Khởi tạo bộ sinh số ngẫu nhiên và tạo cảnh quan
    srand(time(0));
    generateTerrain(); // Tạo dữ liệu địa hình

    // Đặt cây cối ngẫu nhiên lên địa hình
    for (int i = 0; i < 800; ++i) {
        float x = (float)(rand() % 400 - 200);
        float z = (float)(rand() % 400 - 200);
        // Bỏ qua khu vực sân bay và khu vực nước
        if (z > -50 && z < 50 && x > -110 && x < 110) continue;
        if (z < -140) continue;
        float y = getTerrainHeight(x, z);
        if (y < -0.8f) continue; // Không đặt cây dưới nước
        float scale = (float)(rand() % 50) / 100.0f + 0.8f;
        trees.push_back({x, z, y, scale});
    }

    // Đặt nhà cửa ngẫu nhiên lên địa hình
    for (int i = 0; i < 100; ++i) {
        float x = (float)(rand() % 380 - 190);
        float z = (float)(rand() % 300 - 140);
        if (z > -50 && z < 50 && x > -110 && x < 110) continue;
        if (z < -140) continue;
        float y = getTerrainHeight(x, z);
        if (y < -0.8f) continue;
        House newHouse;
        newHouse.x = x; newHouse.y = y; newHouse.z = z;
        newHouse.width = (float)(rand() % 4) + 4.0f;
        newHouse.depth = (float)(rand() % 4) + 4.0f;
        newHouse.height = (float)(rand() % 5) + 5.0f;
        newHouse.r = (float)(rand() % 100) / 200.0f + 0.5f;
        newHouse.g = (float)(rand() % 100) / 200.0f + 0.5f;
        newHouse.b = (float)(rand() % 100) / 200.0f + 0.5f;
        houses.push_back(newHouse);
    }
}

// Hàm chính của chương trình
int main(int argc, char** argv) {
    // Khởi tạo GLUT
    glutInit(&argc, argv);
    // Thiết lập chế độ hiển thị: bộ đệm đôi, màu RGB, có bộ đệm chiều sâu
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(1200, 800); // Kích thước cửa sổ ban đầu
    glutCreateWindow("Mo Phong May Bay");

    init(); // Gọi hàm khởi tạo

    // Đăng ký các hàm callback
    glutDisplayFunc(display);         // Hàm vẽ chính
    glutReshapeFunc(reshape);         // Hàm xử lý thay đổi kích thước cửa sổ
    glutIdleFunc(idle);               // Hàm chạy khi rảnh rỗi (cho animation)
    glutSpecialFunc(specialKeys);     // Hàm xử lý nhấn phím đặc biệt
    glutSpecialUpFunc(specialKeyUp);  // Hàm xử lý nhả phím đặc biệt
    glutKeyboardFunc(keyboard);       // Hàm xử lý nhấn phím thường

    // Bắt đầu vòng lặp chính của GLUT
    glutMainLoop();
    return 0;
}
