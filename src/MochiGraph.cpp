#include "MochiGraph.h"

ColorStruct MochiGraph::GetComplementColor(const ColorStruct& c)
{
    return ColorStruct(
        255 - c.R,
        255 - c.G,
        255 - c.B
    );
}

MochiGraph::GraphData MochiGraph::GetCharacterBitmap(
    const wchar_t* pText,
    int nFontSize,
    ColorStruct textColor,
    int outLineSize,
    ColorStruct outLineColor,
    int boldSize)
{
    GraphData result{};

    auto* pFont = BitFont::Instance;
    if (!pFont || !pFont->InternalPTR || !pText || !*pText)
        return result;

    auto* pData = pFont->InternalPTR;

    const int fontHeight = pData->FontHeight;
    const int stride = pData->SymbolDataSize / fontHeight;

    //-----------------------------------------
    // 计算宽度
    //-----------------------------------------
    int totalWidth = 0;

    for (const wchar_t* p = pText; *p; ++p)
    {
        auto glyph = pFont->GetCharacterBitmap(*p);

        int advance = glyph ? (glyph[0] & 0x0F) : (pData->FontWidth / 2);
        totalWidth += advance + boldSize;
    }

    int width = totalWidth + outLineSize * 2;
    int height = fontHeight + outLineSize * 2 + 1;

    //-----------------------------------------
    // mask
    //-----------------------------------------
    std::vector<uint8_t> mask(width * height, 0);

    int cursorX = outLineSize;

    //-----------------------------------------
    // 画 glyph
    //-----------------------------------------
    for (const wchar_t* p = pText; *p; ++p)
    {
        auto glyph = pFont->GetCharacterBitmap(*p);

        int advance = glyph ? (glyph[0] & 0x0F) : (pData->FontWidth / 2);

        if (!glyph)
        {
            cursorX += advance + boldSize;
            continue;
        }

        BYTE* bitmap = glyph + 1;

        for (int y = 0; y < fontHeight; ++y)
        {
            BYTE* row = bitmap + y * stride;

            for (int x = 0; x < advance && x < 32 * stride; ++x)
            {
                int byteIndex = x >> 3;
                int bitIndex = 7 - (x & 7);   

                if (row[byteIndex] & (1 << bitIndex))
                {
                    int px = cursorX + x;
                    int py = outLineSize + y;

                    if (px >= 0 && py >= 0 && px < width && py < height)
                        mask[py * width + px] = 1;
                }
            }
        }

        cursorX += advance + boldSize;
    }

    //-----------------------------------------
    // 结构
    //-----------------------------------------
    result.Width = width;
    result.Heigth = height;
    result.Data.assign(width * height, ColorStruct(0, 0, 0));

    //-----------------------------------------
    // 描边
    //-----------------------------------------
    if (outLineSize > 0)
    {
        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                if (!mask[y * width + x])
                    continue;

                for (int oy = -outLineSize; oy <= outLineSize; ++oy)
                {
                    for (int ox = -outLineSize; ox <= outLineSize; ++ox)
                    {
                        int nx = x + ox;
                        int ny = y + oy;

                        if (nx < 0 || ny < 0 || nx >= width || ny >= height)
                            continue;

                        auto& pixel = result.Data[ny * width + nx];

                        if (pixel.R == 0 && pixel.G == 0 && pixel.B == 0)
                            pixel = outLineColor;
                    }
                }
            }
        }
    }

    //-----------------------------------------
    // 填充文字颜色
    //-----------------------------------------
    for (int i = 0; i < width * height; ++i)
    {
        if (mask[i])
            result.Data[i] = textColor;
    }

    //-----------------------------------------
    //  缩放
    //-----------------------------------------
    if (nFontSize > 0 && nFontSize != fontHeight)
    {
        float scale = (float)nFontSize / (float)fontHeight;

        int newW = std::max(1, (int)(width * scale));
        int newH = std::max(1, (int)(height * scale));

        std::vector<ColorStruct> scaled(newW * newH);

        for (int y = 0; y < newH; ++y)
        {
            int sy = std::min(height - 1, (int)(y / scale));

            for (int x = 0; x < newW; ++x)
            {
                int sx = std::min(width - 1, (int)(x / scale));

                scaled[y * newW + x] =
                    result.Data[sy * width + sx];
            }
        }

        result.Width = newW;
        result.Heigth = newH;
        result.Data.swap(scaled);
    }

    return result;
}

MochiGraph::GraphData MochiGraph::GetSystemCharacterBitmap(
    const wchar_t* pText,
    int nFontSize,
    ColorStruct textColor,
    int outLineSize,
    ColorStruct outLineColor,
    int boldSize,
    const char* fontFamily)
{
    GraphData result{};

    // 参数合法性校验
    if (!pText || !*pText || nFontSize <= 0 || !fontFamily)
        return result;

    // 1. 字体名转宽字符，适配系统字体接口
    wchar_t wFontName[LF_FACESIZE] = { 0 };
    MultiByteToWideChar(CP_ACP, 0, fontFamily, -1, wFontName, LF_FACESIZE);

    // 2. 创建纯内存DC，不关联任何窗口/表面
    HDC hMemDC = CreateCompatibleDC(NULL);
    SetMapMode(hMemDC, MM_TEXT);
    SetBkMode(hMemDC, TRANSPARENT);
    SetTextAlign(hMemDC, TA_LEFT | TA_TOP);

    // 3. 创建指定规格的系统字体
    int fontHeight = -nFontSize; // 负值=按字形像素高度匹配，字号更精准
    int fontWeight = boldSize > 0 ? FW_BOLD : FW_NORMAL;
    HFONT hFont = CreateFontW(
        fontHeight,
        0, 0, 0,
        fontWeight,
        FALSE, FALSE, FALSE, // 斜体/下划线/删除线
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE,
        wFontName
    );

    if (!hFont)
    {
        DeleteDC(hMemDC);
        return result;
    }

    HFONT hOldFont = (HFONT)SelectObject(hMemDC, hFont);

    // 4. 计算文本实际像素尺寸
    SIZE textSize{};
    GetTextExtentPoint32W(hMemDC, pText, (int)wcslen(pText), &textSize);

    // 总尺寸 = 文本尺寸 + 两侧描边边距，与BitFont版逻辑对齐
    int totalWidth = textSize.cx + outLineSize * 2;
    int totalHeight = textSize.cy + outLineSize * 2;

    // 5. 创建32位DIB区段，直接映射像素缓冲区，无需额外拷贝
    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = totalWidth;
    bmi.bmiHeader.biHeight = -totalHeight; // 负值=从上到下的top-down位图，避免上下颠倒
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    BYTE* pPixelBuffer = nullptr;
    HBITMAP hDib = CreateDIBSection(
        hMemDC, &bmi, DIB_RGB_COLORS,
        (void**)&pPixelBuffer, NULL, 0
    );

    if (!hDib || !pPixelBuffer)
    {
        SelectObject(hMemDC, hOldFont);
        DeleteObject(hFont);
        DeleteDC(hMemDC);
        return result;
    }

    HBITMAP hOldBmp = (HBITMAP)SelectObject(hMemDC, hDib);

    // 6. 背景初始化为纯黑，与你现有绘制逻辑一致：纯黑=透明
    memset(pPixelBuffer, 0, totalWidth * totalHeight * 4);

    // 7. 绘制外描边：圆形偏移遍历，描边边缘更平滑
    if (outLineSize > 0)
    {
        COLORREF strokeColor = RGB(outLineColor.R, outLineColor.G, outLineColor.B);
        SetTextColor(hMemDC, strokeColor);

        for (int dy = -outLineSize; dy <= outLineSize; dy++)
        {
            for (int dx = -outLineSize; dx <= outLineSize; dx++)
            {
                if (dx * dx + dy * dy <= outLineSize * outLineSize)
                {
                    TextOutW(
                        hMemDC,
                        outLineSize + dx,
                        outLineSize + dy,
                        pText,
                        (int)wcslen(pText)
                    );
                }
            }
        }
    }

    // 8. 绘制正文主体
    COLORREF foreColor = RGB(textColor.R, textColor.G, textColor.B);
    SetTextColor(hMemDC, foreColor);
    TextOutW(hMemDC, outLineSize, outLineSize, pText, (int)wcslen(pText));

    // 9. 像素数据转存到 GraphData，BGR 转 RGB 顺序
    result.Width = totalWidth;
    result.Heigth = totalHeight;
    result.Data.resize(totalWidth * totalHeight);

    for (int y = 0; y < totalHeight; y++)
    {
        const BYTE* row = pPixelBuffer + y * totalWidth * 4;
        for (int x = 0; x < totalWidth; x++)
        {
            int idx = y * totalWidth + x;
            BYTE b = row[x * 4 + 0];
            BYTE g = row[x * 4 + 1];
            BYTE r = row[x * 4 + 2];
            result.Data[idx] = ColorStruct(r, g, b);
        }
    }

    // 10. 释放所有GDI资源，无泄漏
    SelectObject(hMemDC, hOldBmp);
    SelectObject(hMemDC, hOldFont);
    DeleteObject(hDib);
    DeleteObject(hFont);
    DeleteDC(hMemDC);

    return result;
}


std::vector<COLORREF> MochiGraph::RGBToInt(GraphData data)
{
    std::vector<COLORREF> result;

    if (data.Data.size() != 0 || data.Width <= 0 || data.Heigth <= 0)
        return result;

    const int pixelCount = data.Width * data.Heigth;

    result.resize(pixelCount);

    for (int i = 0; i < pixelCount; ++i)
    {
        
        result[i] = Drawing::RGB_To_Int(data.Data[i].R, data.Data[i].G, data.Data[i].B);
    }
    return result;
}


void MochiGraph::DrawGraphData(
    GraphData data,
    DSurface* surface,
    Point2D& Location)
{
    
    if (data.Data.empty())
        return;

    if (!surface || !surface->CanLock())
        return;

    BitFont::Instance->Lock((Surface*)surface);

    BYTE* base =
        (BYTE*)surface->Buffer;

    int pitch =
        surface->GetPitch();

    int bpp =
        surface->GetBytesPerPixel(); 

    int sw = surface->Width;
    int sh = surface->Height;

    auto* src =
        data.Data.data();

    for (int y = 0; y < data.Heigth; y++)
    {
        int dstY = Location.Y + y;
        if (dstY < 0 || dstY >= sh)
            continue;

        BYTE* dstLine =
            base + dstY * pitch;

        for (int x = 0; x < data.Width; x++)
        {
            int dstX = Location.X + x;
            if (dstX < 0 || dstX >= sw)
                continue;

            const ColorStruct& c =
                src[y * data.Width + x];

            if (c.R == 0 && c.G == 0 && c.B == 0)
                continue;

            DWORD color =
                Drawing::RGB_To_Int(c.R, c.G, c.B);

            if (bpp == 2)
            {
                *(WORD*)(dstLine + dstX * 2) =
                    (WORD)color;
            }
            else
            {
                *(DWORD*)(dstLine + dstX * 4) =
                    color;
            }
        }
    }

    BitFont::Instance->UnLock((Surface*)surface);
}





RectangleStruct MochiGraph::GetTextDimensions(
    const wchar_t* pText, 
    Point2D pos,
    bool bIsCenterAnchor, 
    int fontSize, 
    int outLineSize, 
    int blodSize, 
    const char* fontFamily)
{
    RectangleStruct retc{};
    MochiGraph::GraphData data{};
    ColorStruct color{};
    if (fontFamily != 0) {
        data = MochiGraph::GetCharacterBitmap(
            pText,
            fontSize,
            color,
            outLineSize,
            color,
            blodSize);

    }
    else {
        data = MochiGraph::GetSystemCharacterBitmap(
            pText,
            fontSize,
            color,
            outLineSize,
            color,
            blodSize,
            fontFamily
        );

    }
    if (data.Data.empty())
        return RectangleStruct();
    return RectangleStruct(pos.X - data.Width /2,pos.Y - data.Heigth / 2,data.Width,data.Heigth);
}

RectangleStruct MochiGraph::GetTextDimensions(
    const wchar_t* pText,
    bool bIsCenterAnchor,
    int fontSize,
    int outLineSize,
    int blodSize,
    const char* fontFamily) {
    Point2D pos{};
    return MochiGraph::GetTextDimensions(pText, pos, bIsCenterAnchor, fontSize, outLineSize, blodSize, fontFamily);
}

RectangleStruct MochiGraph::GetTextDimensions(
    const wchar_t* pText)
{
    return MochiGraph::GetTextDimensions(pText, false, 16, 1, 0, "微软雅黑");
}


void MochiGraph::DrawTextA(
    const wchar_t* pText,
    DSurface* surface,
    Point2D& Location,
    bool bIsCenterAnchor,
    int fontSize,
    ColorStruct textColor,
    int outLineSize,
    ColorStruct outLineColor,
    int blodSize,
    const char* fontFamily)
{

    MochiGraph::GraphData data{};
    if (fontFamily != 0) {
        data = MochiGraph::GetCharacterBitmap(
            pText,
            fontSize,
            textColor,
            outLineSize,
            outLineColor,
            blodSize);

    }
    else {
        data = MochiGraph::GetSystemCharacterBitmap(
            pText,
            fontSize,
            textColor,
            outLineSize,
            outLineColor,
            blodSize,
            fontFamily
        );

    }
    if (data.Data.empty())
        return;

    if (!surface || !surface->CanLock())
        return;

    BitFont::Instance->Lock((Surface*)surface);
    if (bIsCenterAnchor) {
        Location.X -= data.Width / 2;
    }
    BYTE* base =
        (BYTE*)surface->Buffer;

    int pitch =
        surface->GetPitch();

    int bpp =
        surface->GetBytesPerPixel(); // 关键！

    int sw = surface->Width;
    int sh = surface->Height;

    auto* src =
        data.Data.data();

    for (int y = 0; y < data.Heigth; y++)
    {
        int dstY = Location.Y + y;
        if (dstY < 0 || dstY >= sh)
            continue;

        BYTE* dstLine =
            base + dstY * pitch;

        for (int x = 0; x < data.Width; x++)
        {
            int dstX = Location.X + x;
            if (dstX < 0 || dstX >= sw)
                continue;

            const ColorStruct& c =
                src[y * data.Width + x];

            if (c.R == 0 && c.G == 0 && c.B == 0)
                continue;

            DWORD color =
                Drawing::RGB_To_Int(c.R, c.G, c.B);

            if (bpp == 2)
            {
                *(WORD*)(dstLine + dstX * 2) =
                    (WORD)color;
            }
            else
            {
                *(DWORD*)(dstLine + dstX * 4) =
                    color;
            }
        }
    }

    BitFont::Instance->UnLock((Surface*)surface);
}
void MochiGraph::DrawTextA(
    const wchar_t* pText,
    DSurface* surface,
    Point2D& Location,
    const char* fontFamily) {
    MochiGraph::DrawTextA(pText, surface, Location, false, 16, ColorStruct(255, 0, 64), 1, ColorStruct(255, 255, 255), 0, "微软雅黑");
}

void MochiGraph::DrawTextA(
    const wchar_t* pText,
    DSurface* surface,
    Point2D& Location,
    ColorStruct textColor,
    ColorStruct outLineColor,
    const char* fontFamily) {
    MochiGraph::DrawTextA(pText, surface, Location, false, 16, textColor, 1, outLineColor, 0, "微软雅黑");
}





