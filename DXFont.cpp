#include <memory>
#include <algorithm> // Necessário para std::min
#include "DXFont.h"
#include "DXGraphicEngine.h"
#include "Utils/strings.h"
#include "FontImage.h"
#include "drawsub.h"
#include "Def.h"
#include "Engine/Emojize.h"

using namespace DX;

typedef std::shared_ptr<stFontStructure> FontSt_ptr;
bool bCreatedFonts = true;

void DXFont::Init()
{
	AddFontResourceExA("game\\fonts\\Frutiger.ttf", FR_PRIVATE, NULL);
	AddFontResourceExA("game\\fonts\\NotoSans-Regular.ttf", FR_PRIVATE, NULL);
	AddFontResourceExA("game\\fonts\\Arvo-Regular.ttf", FR_PRIVATE, NULL);
	AddFontResourceExA("game\\fonts\\Arvo-Bold.ttf", FR_PRIVATE, NULL);
}

int DXFont::CreateFont(const char* FontName, int iHeight, int iWidth, BOOL Italic, BOOL Bold, int MemValue)
{
	for (UINT i = 0; i < vFontResource.size(); i++)
	{
		if (strcmp(FontName, vFontResource[i].fname) == 0)
		{
			if (vFontResource[i].bold == Bold && vFontResource[i].italic == Italic && vFontResource[i].Width == iWidth && vFontResource[i].Height == iHeight)
				return i;
		}
	}

	stFontStructure pFont;
	memset(&pFont, 0, sizeof(stFontStructure));

	UINT uWeight = FW_NORMAL;

	if (Bold == TRUE)
		uWeight = FW_BOLD;

	D3DXFONT_DESCA s;
	s.Height = iHeight;
	s.Width = iWidth;
	s.Weight = uWeight;
	s.MipLevels = D3DX_DEFAULT;
	s.Italic = Italic;
	s.CharSet = DEFAULT_CHARSET;
	s.OutputPrecision = OUT_DEFAULT_PRECIS;
	s.Quality = CLEARTYPE_QUALITY;
	s.PitchAndFamily = DEFAULT_PITCH | FF_DONTCARE;
	strcpy_s(s.FaceName, FontName);

	D3DXCreateFontIndirectA(GRAPHICENGINE->GetDevice(), &s, &pFont.hFont);

	pFont.Width = iWidth;
	pFont.Height = iHeight;
	pFont.italic = Italic;
	pFont.bold = Bold;
	strcpy_s(pFont.fname, sizeof(pFont.fname), FontName);
	pFont.uWidthWhitespace = 0;

	if (vFontResource.size() == 0)
	{
		pFont.hFont->PreloadCharacters(32, 127);
		pFont.hFont->PreloadCharacters(32, 127);
	}


	int iWidthUnderline = 0;
	if (pFont.hFont)
	{
		RECT r = { 0, 0, 0, 0 };
		pFont.hFont->DrawTextA(nullptr, "_", 1, &r, DT_CALCRECT, -1);
		iWidthUnderline = r.right - r.left;

		r = { 0, 0, 0, 0 };
		pFont.hFont->DrawTextA(nullptr, " _", 2, &r, DT_CALCRECT, -1);
		pFont.uWidthWhitespace = (r.right - r.left) - iWidthUnderline;
	}


	if (MemValue < 0)
		vFontResource.push_back(pFont);
	else
		vFontResource[MemValue] = pFont;

	return vFontResource.size() - 1;
}

// ==============================================================================
// FUNÇÃO CORRIGIDA (GetWidthText)
// ==============================================================================
int DXFont::GetWidthText(int FontObject, const char* Text, INT Size)
{
	// *** CORREÇÃO: 1. Verificação de ponteiro nulo para 'Text' ***
	if (!Text)
		return 0;

	// 2. Verificação de limites do FontObject e acesso seguro (usando size_t para o lado direito)
	if (FontObject < 0 || static_cast<size_t>(FontObject) >= vFontResource.size())
		return 0;

	// Usando referência para evitar cópia desnecessária (embora a cópia não fosse o problema)
	const stFontStructure& pFont = vFontResource[FontObject];

	// 3. Verificação de ponteiro de fonte
	if (!pFont.hFont)
		return 0;

	const std::string strText(Text);
	int iWidthText = 0;

	// *** CORREÇÃO: 4. Definição do limite de iteração seguro ***
	// Garante que não ultrapassará nem o 'Size' nem o tamanho real da string.
	const int iLimit = std::min(Size, static_cast<INT>(strText.length()));

	for (int i = 0; i < iLimit; ++i) // Itera até o limite seguro (iLimit)
	{
		// A verificação 'if (i >= strText.length()) break;' é agora redundante e foi removida

		if (strText[i] == 0x20)
		{
			iWidthText += pFont.uWidthWhitespace;
		}
		else
		{
			// Cria um buffer de 2 bytes: o caractere atual + o terminador nulo
			char tempChar[2] = { strText[i], '\0' };

			RECT rcRect = { 0, 0, 0, 0 };
			if (pFont.hFont)
			{
				// Agora 'tempChar' é uma C-string válida
				// O parâmetro de contagem é alterado para -1 (mais seguro)
				pFont.hFont->DrawTextA(nullptr, tempChar, -1, &rcRect, DT_CALCRECT, D3DCOLOR_XRGB(0, 0, 0));
			}
			// O crash ocorre provavelmente antes, mas esta linha é o ponto de visibilidade
			iWidthText += rcRect.right - rcRect.left;
		}
	}

	return iWidthText;
}

int DXFont::GetHeightText(int FontObject, const char* Text, RECT rRect)
{
	if (static_cast<int>(vFontResource.size()) <= FontObject)
		return 0;

	const stFontStructure pFont = vFontResource[FontObject];

	if (!pFont.hFont)
		return 0;

	pFont.hFont->DrawTextA(nullptr, Text, lstrlenA(Text), &rRect, DT_WORDBREAK | DT_CALCRECT, D3DCOLOR_XRGB(0, 0, 0));
	return rRect.bottom - rRect.top;
}

int DXFont::GetHeightText(int FontObject, UINT uFormat, const char* Text, RECT rRect)
{
	if (static_cast<int>(vFontResource.size()) <= FontObject)
		return 0;

	const stFontStructure pFont = vFontResource[FontObject];

	if (!pFont.hFont)
		return 0;

	pFont.hFont->DrawTextA(nullptr, Text, lstrlenA(Text), &rRect, uFormat | DT_CALCRECT, D3DCOLOR_XRGB(0, 0, 0));
	return rRect.bottom - rRect.top;
}

int DXFont::GetHeightText(int iFontID)
{
	if (static_cast<int>(vFontResource.size()) <= iFontID)
		return 0;


	const stFontStructure pFont = vFontResource[iFontID];

	RECT rcRect = { 0, 0, 0, 0 };


	if (!pFont.hFont)
		return 0;

	return pFont.Height;
}

void DXFont::Draw(int FontObject, int x, int y, const std::string& pText, UINT uFormat, D3DCOLOR Color)
{
	RECT rect{ x, y, RESOLUTION_WIDTH + x, RESOLUTION_HEIGHT + y };

	Draw(FontObject, rect, pText.c_str(), pText.length(), uFormat, Color);
}

void DXFont::Draw(int FontObject, RECT& rRect, LPCTSTR Text, INT Count, UINT uFormat, D3DCOLOR Color)
{
	if (FontObject < 0 || FontObject >= static_cast<int>(vFontResource.size()))
		return;

	const stFontStructure& pFont = vFontResource[FontObject];
	if (!bCreatedFonts || !pFont.hFont || !Text)
		return;

#ifdef UNICODE
	// Projeto em Unicode
	int iCount = Count;
	if (iCount <= 0)
		iCount = lstrlenW(Text);

	// Evitar overflow
	const int BUF_SIZE = 2048;
	wchar_t szBuf[BUF_SIZE] = { 0 };
	wcsncpy_s(szBuf, Text, min(iCount, BUF_SIZE - 1));

	pFont.hFont->DrawTextW(nullptr, szBuf, -1, &rRect, uFormat, Color);

#else
	// Projeto em ANSI
	int iCount = Count;
	if (iCount <= 0)
		iCount = lstrlenA(Text);

	const int BUF_SIZE = 2048;
	char szBuf[BUF_SIZE] = { 0 };
	strncpy_s(szBuf, Text, min(iCount, BUF_SIZE - 1));

	pFont.hFont->DrawTextA(nullptr, szBuf, -1, &rRect, uFormat, Color);
#endif
}

void DXFont::Draw(int FontObject, RECT& rRect, const std::string& strText, UINT uFormat, D3DCOLOR Color)
{
	Draw(FontObject, rRect, strText.c_str(), strText.length(), uFormat, Color);
}

void DXFont::DrawBellatraFont(int x, int y, float Size, DWORD Color, const char* Text, ...)
{
	va_list ap;
	char szBuf[2048];
	memset(szBuf, 0, 2048);
	va_start(ap, Text);
	_vsnprintf_s(szBuf, 2048, 2047, Text, ap);
	va_end(ap);

	DrawFontImage(szBuf, x, y, Color, Size);
}


void DXFont::OnResetDevice()
{
	if (vFontResource.size() == 0)
		return;

	// Note: Normalmente, ID3DXFont::OnResetDevice() é usado para recarregar a fonte.
	for (int i = 0; i < static_cast<int>(vFontResource.size()); i++)
		vFontResource[i].hFont->OnResetDevice();
}

void DXFont::OnLostDevice()
{
	if (vFontResource.size() == 0)
		return;

	// Note: Normalmente, ID3DXFont::OnLostDevice() é usado para liberar os dados da fonte
	for (int i = 0; i < static_cast<int>(vFontResource.size()); i++)
		vFontResource[i].hFont->OnLostDevice();
}

void DXFont::ReCreateFontDevice()
{
	if (vFontResource.size() == 0)
		return;

	// Esta função precisa ser revisada, pois atualmente não faz nada.
	// Se ela for chamada após OnLostDevice, ela DEVE recriar ou resetar as fontes.
	auto pFont = std::make_shared<stFontStructure>();

	for (int i = 0; i < static_cast<int>(vFontResource.size()); i++)
	{
		// Ações de recriação/reset do dispositivo seriam colocadas aqui se
		// OnResetDevice não for chamado separadamente.
	}

	bCreatedFonts = true;
}


DXFont::~DXFont()
{
}

D3DCOLOR fontColor = D3DCOLOR_ARGB(255, 255, 255, 255);

int DX::DrawText(HDC hdc, int x, int y, LPCTSTR lpszString, int nCount)
{
	if (dsDrawOffset_X || dsDrawOffset_Y)
	{
		if (dsDrawOffsetArray & dsARRAY_RIGHT)
			x += dsDrawOffset_X;

		if (dsDrawOffsetArray & dsARRAY_BOTTOM)
			y += dsDrawOffset_Y;
	}

	RECT rc;
	rc.left = x;
	rc.right = x + RESOLUTION_WIDTH;
	rc.top = y;
	rc.bottom = y + RESOLUTION_HEIGHT;

	FONTHANDLER->Draw(0, rc, lpszString, nCount, DT_WORDBREAK, fontColor);

	return TRUE;
}

int DX::DrawTextFont(int x, int y, LPCTSTR lpszString, COLORREF crColor, int Font)
{
	if (dsDrawOffset_X || dsDrawOffset_Y)
	{
		if (dsDrawOffsetArray & dsARRAY_RIGHT)
			x += dsDrawOffset_X;

		if (dsDrawOffsetArray & dsARRAY_BOTTOM)
			y += dsDrawOffset_Y;
	}

	RECT rc;
	rc.left = x;
	rc.right = x + RESOLUTION_WIDTH;
	rc.top = y;
	rc.bottom = y + RESOLUTION_HEIGHT;

	FONTHANDLER->Draw(Font, rc, lpszString, strlen(lpszString), DT_WORDBREAK, D3DCOLOR_RGBA(GetRValue(crColor), GetGValue(crColor), GetBValue(crColor), 255));

	return TRUE;
}

void DX::SetFontTextColor(COLORREF crColor)
{
	fontColor = D3DCOLOR_RGBA(GetRValue(crColor), GetGValue(crColor), GetBValue(crColor), 255);
}


BOOL DX::GetTextExtentPoint(HDC hdc, LPCTSTR lpString, int c, LPSIZE  lpSize)
{

	RECT rcRect = { 0,0,0,0 };

	lpSize->cx = FONTHANDLER->GetWidthText(0, lpString, c);
	lpSize->cy = FONTHANDLER->GetHeightText(0, lpString, RECT{ 0,0,0,0 });

	return TRUE;
}
// } (A chave de fechamento final foi removida/corrigida, assumindo que era um erro de formatação)