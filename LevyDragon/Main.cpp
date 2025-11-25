#include "wtaPolygon.hpp"

constexpr auto MARGIN(20);
constexpr auto ITERATIONS(16u);
constexpr auto ZOOM_STEP(1.1);
constexpr auto ZOOM_MIN(1e-2);
constexpr auto ZOOM_MAX(100.);

auto zoom(1.);

auto GenerateDragon(void)
-> wta::Polygon_t
{
	wta::Polygon_t points{{}, {1., .0}};

	for(std::size_t i{}; i < ITERATIONS; ++i)
	{
		wta::Polygon_t next;
		next.push_back(points.front());

		for(std::size_t j{}; j < points.size() - 1; ++j)
		{
			const auto& p1(points[j]);
			const auto& p2(points[j + 1]);
			const auto pa(p1 + p2);
			const auto mid(pa / 2.);
			const auto pb(p2 - p1);
			const auto pc(pb / 2.);
			auto pd(pc);
			pd.swap();
			pd.setx(-pd.getx());

			const auto pe(mid + pd);
			next.push_back(pe);
			next.push_back(p2);
		}

		points = std::move(next);
	}

	return points;
}

void DrawDragon(HDC hdc, const RECT& rc)
{
	const auto points(GenerateDragon());
	auto pmin(points.front());
	auto pmax(points.front());

	for(const auto& pt : points)
	{
		pmin.setx(std::min(pmin.getx(), pt.getx()));
		pmin.sety(std::min(pmin.gety(), pt.gety()));
		pmax.setx(std::max(pmax.getx(), pt.getx()));
		pmax.sety(std::max(pmax.gety(), pt.gety()));
	}

	const auto pd(pmax - pmin);
	const wta::iPoint_t LeftTop(rc.left, rc.top);
	const wta::iPoint_t RightBottom(rc.right, rc.bottom);
	const auto dimensions(RightBottom - LeftTop);
	const auto pa(dimensions - 2 * MARGIN);
	const wta::Point_t fpa(pa);
	const auto pb(fpa / pd);
	const auto scale(pb.min() * zoom);
	const auto pc(pmin + pmax);
	const auto center(pc / 2.);
	const auto pe(LeftTop + RightBottom);
	const auto pf(pe / 2);

	for(std::size_t i{}; i < points.size() - 1; i++)
	{
		const auto& p1(points[i]);
		const auto& p2(points[i + 1]);
		const auto q1(p1 - center);
		const auto r1(q1 * scale);
		const auto s1(r1 + pf);
		const auto t1(s1.getiPoint());
		const auto q2(p2 - center);
		const auto r2(q2 * scale);
		const auto s2(r2 + pf);
		const auto t2(s2.getiPoint());

		const auto d(static_cast<double>(i) / static_cast<double>(points.size()));
		const auto d1(1. - d);
		const auto r(static_cast<int>(9. * d1 * std::pow(d, 3) * 255.));
		const auto g(static_cast<int>(15. * std::pow(d1, 2) * std::pow(d, 2) * 255.));
		const auto b(static_cast<int>(8.5 * std::pow(d1, 3) * d * 255.));

		auto pen(CreatePen(PS_SOLID, 1, RGB(r, g, b)));
		auto oldPen(SelectObject(hdc, pen));
		MoveToEx(hdc, t1.getx(), t1.gety(), nullptr);
		LineTo(hdc, t2.getx(), t2.gety());
		SelectObject(hdc, oldPen);
		DeleteObject(pen);
	}
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	LRESULT ret{};
	static RECT rc{};

	switch(msg)
	{
	case WM_CREATE:
		GetClientRect(hwnd, &rc);
		break;

	case WM_DESTROY:
		PostQuitMessage(0);
		break;

	case WM_KEYDOWN:
		if(wParam == VK_ESCAPE)
		{
			PostMessageW(hwnd, WM_CLOSE, wParam, lParam);
		}
		break;

	case WM_MOUSEWHEEL:
	{
		const auto delta(GET_WHEEL_DELTA_WPARAM(wParam));
		zoom *= delta > 0 ? ZOOM_STEP : 1. / ZOOM_STEP;
		zoom = std::clamp(zoom, ZOOM_MIN, ZOOM_MAX);
		InvalidateRect(hwnd, nullptr, FALSE);
		break;
	}

	case WM_PAINT:
	{
		PAINTSTRUCT ps{};
		auto hdc(BeginPaint(hwnd, &ps));

		auto brush(static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
		FillRect(hdc, &rc, brush);

		DrawDragon(hdc, rc);

		EndPaint(hwnd, &ps);
		break;
	}

	case WM_SIZE:
		GetClientRect(hwnd, &rc);
		InvalidateRect(hwnd, nullptr, FALSE);
		break;

	default:
		ret = DefWindowProcW(hwnd, msg, wParam, lParam);
	}

	return ret;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow)
{
	const WNDCLASSEXW wc
	{
		.cbSize{sizeof(WNDCLASSEXW)},
		.style{CS_HREDRAW | CS_VREDRAW},
		.lpfnWndProc{WindowProc},
		.cbClsExtra{},
		.cbWndExtra{},
		.hInstance{hInstance},
		.hIcon{LoadIconW(nullptr, IDI_APPLICATION)},
		.hCursor{LoadCursorW(nullptr, IDC_ARROW)},
		.hbrBackground{static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH))},
		.lpszMenuName{nullptr},
		.lpszClassName{L"LevyDragonClass"},
		.hIconSm{}
	};

	if(!RegisterClassExW(&wc))
	{
		return EXIT_FAILURE;
	}

	const wta::iPoint_t dimensions(800);
	auto hwnd(CreateWindowExW(0, wc.lpszClassName, L"Levy Dragon", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
		dimensions.getx(), dimensions.gety(), nullptr, nullptr, hInstance, nullptr));

	if(!hwnd)
	{
		return EXIT_FAILURE;
	}

	ShowWindow(hwnd, nCmdShow);
	UpdateWindow(hwnd);

	MSG msg{};

	while(GetMessageW(&msg, nullptr, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}

	return static_cast<int>(msg.wParam);
}
