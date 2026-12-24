#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <d2d1.h>
#include <dwrite.h>
#include <xinput.h>
#include <wrl/client.h>
#include <cmath>
#include <algorithm>
#include <chrono>
#include "shader.inc"
using Microsoft::WRL::ComPtr;
ComPtr<ID3D11Device> dev; ComPtr<ID3D11DeviceContext> ctx; ComPtr<IDXGISwapChain> swap;
ComPtr<ID3D11RenderTargetView> rtv; ComPtr<ID3D11VertexShader> vs; ComPtr<ID3D11PixelShader> ps; ComPtr<ID3D11Buffer> cb;
ComPtr<ID2D1Factory> factory; ComPtr<ID2D1RenderTarget> target; ComPtr<ID2D1SolidColorBrush> brush;
ComPtr<IDWriteFactory> dw; ComPtr<IDWriteTextFormat> big,smallFont;
HWND window; int selected=0,section=2; bool guide=false,detail=false; float focus=0; DWORD previous=0;
auto start=std::chrono::steady_clock::now(), last=start;
const wchar_t* sections[]={L"Welcome",L"Spotlight",L"My Xbox",L"Friends",L"Game Marketplace",L"Video Marketplace",L"Inside Xbox"};
const wchar_t* cards[][4]={{L"Welcome to Xbox",L"Explore NXE",L"Your Avatar",L"Get Started"},{L"Spotlight",L"Featured Games",L"New Releases",L"Community"},{L"Play Disc",L"Player 1",L"Game Library",L"System Settings"},{L"Friends",L"Party",L"Messages",L"Add Friend"},{L"Game Marketplace",L"Arcade",L"Demos",L"Add-ons"},{L"Video Marketplace",L"Movies",L"TV Shows",L"Video Library"},{L"Inside Xbox",L"News",L"Tips",L"Community"}};
float channel=2,overlay=0;
bool resize(){if(!swap)return false;ctx->OMSetRenderTargets(0,nullptr,nullptr);brush.Reset();target.Reset();rtv.Reset();if(FAILED(swap->ResizeBuffers(0,0,0,DXGI_FORMAT_UNKNOWN,0)))return false;ComPtr<ID3D11Texture2D> tex;if(FAILED(swap->GetBuffer(0,IID_PPV_ARGS(&tex))))return false;if(FAILED(dev->CreateRenderTargetView(tex.Get(),nullptr,&rtv)))return false;ComPtr<IDXGISurface> surf;if(FAILED(tex.As(&surf)))return false;auto prop=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE));if(FAILED(factory->CreateDxgiSurfaceRenderTarget(surf.Get(),&prop,&target)))return false;return SUCCEEDED(target->CreateSolidColorBrush(D2D1::ColorF(1,1,1),&brush));}
bool init(){DXGI_SWAP_CHAIN_DESC d={};d.BufferCount=2;d.BufferDesc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;d.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;d.OutputWindow=window;d.SampleDesc.Count=1;d.Windowed=TRUE;d.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
HRESULT hr=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,&d,&swap,&dev,nullptr,&ctx);
if(FAILED(hr))hr=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,&d,&swap,&dev,nullptr,&ctx);if(FAILED(hr))return false;
ComPtr<ID3DBlob> a,b,err; if(FAILED(D3DCompile(shaderSource,sizeof(shaderSource)-1,nullptr,nullptr,nullptr,"VS","vs_4_0",0,0,&a,&err)))return false;if(FAILED(D3DCompile(shaderSource,sizeof(shaderSource)-1,nullptr,nullptr,nullptr,"PS","ps_4_0",0,0,&b,&err)))return false;
if(FAILED(dev->CreateVertexShader(a->GetBufferPointer(),a->GetBufferSize(),nullptr,&vs))||FAILED(dev->CreatePixelShader(b->GetBufferPointer(),b->GetBufferSize(),nullptr,&ps)))return false;
D3D11_BUFFER_DESC bd={};bd.ByteWidth=16;bd.Usage=D3D11_USAGE_DEFAULT;bd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;if(FAILED(dev->CreateBuffer(&bd,nullptr,&cb)))return false;
if(FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.GetAddressOf())))return false;if(FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),reinterpret_cast<IUnknown**>(dw.GetAddressOf()))))return false;
if(FAILED(dw->CreateTextFormat(L"Segoe UI",nullptr,DWRITE_FONT_WEIGHT_LIGHT,DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,42,L"en-us",&big)))return false;if(FAILED(dw->CreateTextFormat(L"Segoe UI",nullptr,DWRITE_FONT_WEIGHT_NORMAL,DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,22,L"en-us",&smallFont)))return false;return resize();}
void box(float x,float y,float w,float h,D2D1_COLOR_F c){brush->SetColor(c);target->FillRectangle(D2D1::RectF(x,y,x+w,y+h),brush.Get());}
void text(const wchar_t* s,float x,float y,float w,float h,bool large=false){brush->SetColor(D2D1::ColorF(1,1,1));target->DrawText(s,(UINT32)wcslen(s),large?big.Get():smallFont.Get(),D2D1::RectF(x,y,x+w,y+h),brush.Get());}
void key(WPARAM k){if(k==VK_ESCAPE){if(guide)guide=false;else if(detail)detail=false;else guide=true;return;}if(k==VK_RETURN){if(guide)guide=false;else detail=!detail;return;}if(guide||detail)return;if(k==VK_LEFT)selected=(selected+3)%4;if(k==VK_RIGHT)selected=(selected+1)%4;if(k==VK_UP){section=(section+6)%7;selected=0;}if(k==VK_DOWN){section=(section+1)%7;selected=0;}}
void frame(){if(!target||IsIconic(window))return;auto now=std::chrono::steady_clock::now();float t=std::chrono::duration<float>(now-start).count(),dt=std::min(.05f,std::chrono::duration<float>(now-last).count());last=now;channel+=(section-channel)*std::min(1.f,dt*9);overlay+=((guide||detail?1.f:0.f)-overlay)*std::min(1.f,dt*12);focus+=(selected-focus)*std::min(1.f,dt*10);
XINPUT_STATE pad={};if(XInputGetState(0,&pad)==ERROR_SUCCESS){DWORD p=pad.Gamepad.wButtons,n=p&~previous;previous=p;if(n&XINPUT_GAMEPAD_DPAD_LEFT)key(VK_LEFT);if(n&XINPUT_GAMEPAD_DPAD_RIGHT)key(VK_RIGHT);if(n&XINPUT_GAMEPAD_DPAD_UP)key(VK_UP);if(n&XINPUT_GAMEPAD_DPAD_DOWN)key(VK_DOWN);if(n&XINPUT_GAMEPAD_A)key(VK_RETURN);if(n&XINPUT_GAMEPAD_B)key(VK_ESCAPE);if(n&XINPUT_GAMEPAD_START)guide=!guide;}
auto size=target->GetPixelSize();float data[]={t,focus,std::clamp((t-1.f)/2.f,0.f,1.f),float(size.width)/std::max(1u,size.height)};ctx->UpdateSubresource(cb.Get(),0,nullptr,data,0,0);D3D11_VIEWPORT vp={0,0,float(size.width),float(size.height),0,1};ctx->RSSetViewports(1,&vp);ctx->OMSetRenderTargets(1,rtv.GetAddressOf(),nullptr);ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);ctx->VSSetShader(vs.Get(),nullptr,0);ctx->PSSetShader(ps.Get(),nullptr,0);ctx->PSSetConstantBuffers(0,1,cb.GetAddressOf());ctx->Draw(3,0);ctx->OMSetRenderTargets(0,nullptr,nullptr);ctx->Flush();
target->BeginDraw();target->SetTransform(D2D1::Matrix3x2F::Scale(float(size.width)/1280,float(size.height)/720));if(t<3){text(L"massXbox360",480,310,500,100,true);}else{text(L"Player 1",1000,38,240,50);text(L"0 G",1100,75,120,40);
for(int j=0;j<7;j++){float y=145+(j-channel)*39;if(y<25||y>270)continue;text(sections[j],85,y,450,55,j==section);}
for(int j=3;j>=0;j--){float dist=j-focus;if(dist<-.9f)continue;float z=std::max(0.f,dist),scale=1/(1+z*.24f),x=105+dist*310/(1+z*.12f),w=300*scale,h=310*scale,y=490-h;float skew=35*z/(1+z);
auto base=D2D1::Matrix3x2F::Scale(float(size.width)/1280,float(size.height)/720);
target->SetTransform(D2D1::Matrix3x2F(1,skew/w,0,1,x,y)*base);
box(0,0,w,h,D2D1::ColorF(.20f,.48f,.035f));box(0,0,w,h*.12f,D2D1::ColorF(.62f,.79f,.24f));box(0,h*.84f,w,h*.16f,D2D1::ColorF(.10f,.28f,.025f));text(cards[section][j],14,h*.70f,w-25,h*.28f);
brush->SetColor(D2D1::ColorF(.91f,.96f,.84f));if(j==0){target->FillEllipse(D2D1::Ellipse(D2D1::Point2F(w*.5f,h*.37f),w*.23f,w*.23f),brush.Get());brush->SetColor(D2D1::ColorF(.25f,.48f,.08f));target->FillEllipse(D2D1::Ellipse(D2D1::Point2F(w*.5f,h*.37f),w*.055f,w*.055f),brush.Get());}else if(j==1){target->FillEllipse(D2D1::Ellipse(D2D1::Point2F(w*.5f,h*.30f),w*.12f,w*.12f),brush.Get());target->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(w*.32f,h*.43f,w*.68f,h*.68f),15,15),brush.Get());}else{for(int k=0;k<3;k++)target->FillRectangle(D2D1::RectF(w*.22f,h*.25f+k*24,w*.78f,h*.25f+k*24+12),brush.Get());}
if(j==selected){brush->SetColor(D2D1::ColorF(.95f,1,.85f));target->DrawRectangle(D2D1::RectF(0,0,w,h),brush.Get(),3);}
target->SetTransform(base);for(int k=0;k<24;k++)box(x,492+k*3,w,3,D2D1::ColorF(.35f,.57f,.12f,.18f*(1-k/24.f)));}
text(L"A  Select     B  Back     X  Guide",85,650,1100,50);if(overlay>.01f){box(0,0,1280,720,D2D1::ColorF(0,0,0,.45f*overlay));float y=140+(1-overlay)*100;box(300,y,680,440,D2D1::ColorF(.12f,.22f,.34f,overlay));text(guide?L"Xbox Guide":cards[section][selected],340,y+35,600,80,true);text(guide?L"Player 1   |   Local profile":L"Preview - feature not implemented yet.",340,y+145,600,80);text(L"Enter / Esc - Close",340,y+360,600,50);}}HRESULT hr=target->EndDraw();if(hr==D2DERR_RECREATE_TARGET)resize();swap->Present(1,0);}
LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){switch(m){case WM_SIZE:if(w!=SIZE_MINIMIZED&&swap)resize();return 0;case WM_KEYDOWN:key(w);return 0;case WM_DESTROY:PostQuitMessage(0);return 0;}return DefWindowProcW(h,m,w,l);}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,LPWSTR,int){WNDCLASSW wc={};wc.hInstance=h;wc.lpfnWndProc=proc;wc.lpszClassName=L"massXbox360";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassW(&wc);window=CreateWindowW(wc.lpszClassName,L"massXbox360 — NXE Preview",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1280,760,nullptr,nullptr,h,nullptr);if(!window||!init()){MessageBoxW(nullptr,L"Graphics initialization failed.",L"massXbox360",MB_ICONERROR);return 1;}ShowWindow(window,SW_SHOW);MSG msg={};for(;;){while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){if(msg.message==WM_QUIT)return 0;TranslateMessage(&msg);DispatchMessageW(&msg);}if(IsIconic(window))Sleep(50);else frame();}}
