#pragma once

#include <Gear/Core/RenderTask.h>

#include <Gear/DevEssential.h>

#include <Gear/Gear2D/PrimitiveBatch.h>

#include <DirectXMath.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "json.hpp"

using namespace Gear::Core::Gear2D;

class MyRenderTask : public RenderTask
{
public:

	MyRenderTask() :
		batch(makeUnique<PrimitiveBatch>(context)),
		imageWidth(1.f),
		imageHeight(1.f),
		pathIndex(0),
		completedCount(0),
		time(0),
		contourComplete(false),
		lastPoint(0.f, 0.f),
		clearRequested(true),
		stepsPerFrame(8),
		lineWidth(1.5f),
		margin(0.95f),
		showEpicycles(true),
		epicycleLimit(0),
		showFrame(true),
		paused(false),
		pendingReset(false),
		pendingNext(false),
		pendingPrev(false)
	{
		const float paperColor[4] = { 1.0f, 1.0f, 1.0f, 1.f };

		msaaSampleLevel = D3D12Core::SAMPLE::getMaxSampleLevel();

		const uint32_t msaaSampleQuality = D3D12Core::SAMPLE::getMaxSampleQuality();

		accumulationTexture = ResourceManager::createMultisampledRenderTextureView(
			Graphics::getWidth(),
			Graphics::getHeight(),
			FMT::RGBA8UN,
			1,
			msaaSampleLevel,
			false,
			FMT::RGBA8UN,
			msaaSampleQuality,
			paperColor);

		resolveTexture = ResourceManager::createGraphicsTexture(
			Graphics::getWidth(),
			Graphics::getHeight(),
			FMT::RGBA8UN,
			1,
			1,
			false,
			paperColor);

		accumulationTexture->getTexture()->setName(L"FourierDrawing MSAA Accumulation Texture");

		resolveTexture->getTexture()->setName(L"FourierDrawing Resolved Texture");

		loadFourierData(L"fourier.json");

		if (contours.empty())
		{
			throw std::runtime_error("fourier.json 中没有轮廓数据");
		}

		startContour();
	}

	~MyRenderTask() = default;

	void imGuiCall() override
	{
		ImGui::Begin("Fourier Drawing");

		if (!contours.empty())
		{
			const Contour& c = contours[static_cast<size_t>(pathIndex)];

			ImGui::Text("contour %d / %d   done: %d",
			            pathIndex + 1,
			            static_cast<int>(contours.size()),
			            completedCount);
			ImGui::Text("samples: %d   coeffs: %d", c.sampleCount, static_cast<int>(c.coeffs.size()));
			ImGui::Text("image: %.0f x %.0f", imageWidth, imageHeight);
			ImGui::Text("MSAA: %ux", static_cast<unsigned>(1u << msaaSampleLevel));
			ImGui::ProgressBar(static_cast<float>(time) / static_cast<float>(c.sampleCount));
		}

		ImGui::SliderInt("steps / frame", &stepsPerFrame, 1, 64);
		ImGui::SliderFloat("line width (image px)", &lineWidth, 0.5f, 8.f);
		ImGui::SliderFloat("margin", &margin, 0.5f, 1.f);
		ImGui::Checkbox("show epicycles", &showEpicycles);
		ImGui::SliderInt("epicycle limit (0=all)", &epicycleLimit, 0, 1024);
		if (ImGui::Checkbox("frame", &showFrame))
		{
			pendingReset = true;
		}
		ImGui::Checkbox("paused", &paused);

		if (ImGui::Button("Restart"))
		{
			pendingReset = true;
		}
		ImGui::SameLine();
		if (ImGui::Button("Prev"))
		{
			pendingPrev = true;
		}
		ImGui::SameLine();
		if (ImGui::Button("Next"))
		{
			pendingNext = true;
		}

		ImGui::End();
	}

protected:

	void recordCommand() override
	{
		const float canvasW = static_cast<float>(Graphics::getWidth());
		const float canvasH = static_cast<float>(Graphics::getHeight());

		handlePendingActions();

		// 画布适配：按画布宽高与输入图像宽高做等比缩放 + 居中 + y 翻转
		const float scale = std::min(canvasW / imageWidth, canvasH / imageHeight) * margin;
		const float drawW = imageWidth * scale;
		const float drawH = imageHeight * scale;
		const float offsetX = (canvasW - drawW) * 0.5f;
		const float offsetY = (canvasH - drawH) * 0.5f;

		const float inkR = 0.0f;
		const float inkG = 0.0f;
		const float inkB = 0.0f;

		const float strokeWidth = lineWidth * scale;

		struct Segment
		{
			DirectX::XMFLOAT2 a;
			DirectX::XMFLOAT2 b;
		};

		const bool needClear = clearRequested;
		clearRequested = false;

		std::vector<Segment> segments;
		segments.reserve(static_cast<size_t>(std::max(1, stepsPerFrame) + 8));

		// 清屏重绘时，先画完整的矩形装饰框线（与内容区域同尺寸的四条边）
		if (needClear && showFrame)
		{
			const float left = offsetX;
			const float right = offsetX + drawW;
			const float bottom = offsetY;
			const float top = offsetY + drawH;

			const DirectX::XMFLOAT2 corners[4] = {
				DirectX::XMFLOAT2(left, bottom),
				DirectX::XMFLOAT2(right, bottom),
				DirectX::XMFLOAT2(right, top),
				DirectX::XMFLOAT2(left, top),
			};

			for (int i = 0; i < 4; ++i)
			{
				segments.push_back({ corners[i], corners[(i + 1) % 4] });
			}
		}

		if (!paused && !contours.empty())
		{
			if (contourComplete)
			{
				advanceContour();
			}

			const Contour& c = contours[static_cast<size_t>(pathIndex)];

			int remaining = stepsPerFrame;

			while (remaining > 0 && !contourComplete)
			{
				++time;

				const DirectX::XMFLOAT2 nextPoint = evaluate(c, time);

				segments.push_back({ toCanvas(lastPoint, scale, offsetX, offsetY),
				                     toCanvas(nextPoint, scale, offsetX, offsetY) });

				lastPoint = nextPoint;
				--remaining;

				if (time >= c.sampleCount)
				{
					contourComplete = true;
				}
			}
		}

		batch->beginFrame();

		if (needClear || !segments.empty())
		{
			const float paperColor[4] = { 1.0f, 1.0f, 1.0f, 1.f };

			context->setRenderTargets({ accumulationTexture->getRTVMip(0) }, {});
			context->setViewportSimple(accumulationTexture->get2Dimension());

			if (needClear)
			{
				context->clearRenderTarget(accumulationTexture->getRTVMip(0), paperColor);
			}

			if (!segments.empty())
			{
				for (const Segment& seg : segments)
				{
					batch->drawRoundCapLine(seg.a.x, seg.a.y, seg.b.x, seg.b.y,
					                        strokeWidth, inkR, inkG, inkB, 1.f);
				}

				batch->flush();
			}
		}

		// 把多重采样累积纹理解析到单采样纹理，再 blit 到后备缓冲
		context->resolveSubresource(resolveTexture->getResolveDesc(0u),
		                            accumulationTexture->getResolveDesc(0u));

		blit(*resolveTexture);

		// 在独立的后备缓冲 pass 中绘制当前轮廓的本轮（Epicycle）圆圈链
		if (showEpicycles && !contours.empty())
		{
			context->setDefRenderTarget();
			context->setViewportSimple(Graphics::getWidth(), Graphics::getHeight());

			drawEpicycles(contours[static_cast<size_t>(pathIndex)],
			              time, scale, offsetX, offsetY);

			batch->flush();
		}

		batch->endFrame();
	}

private:

	struct Coeff
	{
		int freq;
		double re;
		double im;
		double omega;
	};

	struct Contour
	{
		int sampleCount = 0;
		std::string layer;
		std::vector<Coeff> coeffs;
	};

	void loadFourierData(const wchar_t* const fileName)
	{
		const File::Path filePath(fileName);

		std::ifstream ifs(filePath.cstr());

		if (!ifs.is_open())
		{
			throw std::runtime_error("无法打开 Assets/fourier.json");
		}

		nlohmann::json j;
		ifs >> j;

		imageWidth = j.value("width", 1.0f);
		imageHeight = j.value("height", 1.0f);

		const auto& jPaths = j.at("paths");

		contours.reserve(jPaths.size());

		for (const auto& jPath : jPaths)
		{
			Contour c;

			c.sampleCount = jPath.at("sample_count").get<int>();

			if (jPath.contains("layer") && !jPath["layer"].is_null())
			{
				c.layer = jPath["layer"].get<std::string>();
			}

			const double twoPi = 6.283185307179586476925286766559;
			const auto& jCoeffs = jPath.at("coeffs");

			c.coeffs.reserve(jCoeffs.size());

			for (const auto& jCoeff : jCoeffs)
			{
				Coeff coeff;

				coeff.freq = jCoeff.at("freq").get<int>();
				coeff.re = jCoeff.at("re").get<double>();
				coeff.im = jCoeff.at("im").get<double>();
				coeff.omega = twoPi * static_cast<double>(coeff.freq)
					/ static_cast<double>(std::max(1, c.sampleCount));

				c.coeffs.push_back(coeff);
			}

			contours.push_back(std::move(c));
		}

		LOGUSER() << "FourierDrawing: loaded" << contours.size()
		          << "contours, image" << imageWidth << "x" << imageHeight;
	}

	DirectX::XMFLOAT2 evaluate(const Contour& c, const int t) const
	{
		double x = 0.0;
		double y = 0.0;

		for (const Coeff& coeff : c.coeffs)
		{
			const double angle = coeff.omega * static_cast<double>(t);
			const double cs = std::cos(angle);
			const double sn = std::sin(angle);

			// (re + i*im) * (cos + i*sin)
			x += coeff.re * cs - coeff.im * sn;
			y += coeff.re * sn + coeff.im * cs;
		}

		return DirectX::XMFLOAT2(static_cast<float>(x), static_cast<float>(y));
	}

	DirectX::XMFLOAT2 toCanvas(const DirectX::XMFLOAT2& p,
	                           const float scale,
	                           const float offsetX,
	                           const float offsetY) const
	{
		return DirectX::XMFLOAT2(offsetX + p.x * scale,
		                         offsetY + (imageHeight - p.y) * scale);
	}

	void drawEpicycles(const Contour& c, const int t,
	                   const float scale,
	                   const float offsetX,
	                   const float offsetY)
	{
		const int total = static_cast<int>(c.coeffs.size());
		const int limit = epicycleLimit > 0 ? std::min(epicycleLimit, total) : total;

		// 与老项目一致：所有本轮首尾相连，圆心画圆、相邻圆心画半径连线
		DirectX::XMFLOAT2 curImg(0.f, 0.f);
		DirectX::XMFLOAT2 curCanvas = toCanvas(curImg, scale, offsetX, offsetY);

		const float r = 0.05f;
		const float g = 0.05f;
		const float b = 0.05f;
		const float a = 0.25f;

		for (int i = 0; i < limit; ++i)
		{
			const Coeff& coeff = c.coeffs[static_cast<size_t>(i)];

			const double angle = coeff.omega * static_cast<double>(t);
			const double cs = std::cos(angle);
			const double sn = std::sin(angle);

			const float dx = static_cast<float>(coeff.re * cs - coeff.im * sn);
			const float dy = static_cast<float>(coeff.re * sn + coeff.im * cs);

			const DirectX::XMFLOAT2 nextImg(curImg.x + dx, curImg.y + dy);
			const DirectX::XMFLOAT2 nextCanvas = toCanvas(nextImg, scale, offsetX, offsetY);

			const float radiusPx = static_cast<float>(std::hypot(coeff.re, coeff.im)) * scale;

			if (radiusPx > 0.5f)
			{
				batch->drawCircle(curCanvas.x, curCanvas.y, radiusPx, 1.f, r, g, b, a);
			}

			batch->drawLine(curCanvas.x, curCanvas.y, nextCanvas.x, nextCanvas.y,
			                1.f, r, g, b, a);

			curImg = nextImg;
			curCanvas = nextCanvas;
		}
	}

	void startContour()
	{
		time = 0;
		contourComplete = false;
		lastPoint = contours.empty() ? DirectX::XMFLOAT2(0.f, 0.f)
		                             : evaluate(contours[static_cast<size_t>(pathIndex)], 0);
	}

	void advanceContour()
	{
		const int count = static_cast<int>(contours.size());

		++completedCount;

		pathIndex = (pathIndex + 1) % count;

		if (pathIndex == 0)
		{
			// 整轮回放结束，回到第一个轮廓时保留累积纹理，不清理画面
			completedCount = 0;
		}

		startContour();
	}

	void handlePendingActions()
	{
		if (pendingReset.exchange(false))
		{
			pathIndex = 0;
			completedCount = 0;
			clearRequested = true;
			startContour();
		}
		if (pendingNext.exchange(false) && !contours.empty())
		{
			pathIndex = (pathIndex + 1) % static_cast<int>(contours.size());
			completedCount = 0;
			clearRequested = true;
			startContour();
		}
		if (pendingPrev.exchange(false) && !contours.empty())
		{
			const int count = static_cast<int>(contours.size());
			pathIndex = (pathIndex + count - 1) % count;
			completedCount = 0;
			clearRequested = true;
			startContour();
		}
	}

	UniquePtr<PrimitiveBatch> batch;

	RenderTextureViewPtr accumulationTexture;

	RenderTextureViewPtr resolveTexture;

	uint32_t msaaSampleLevel = 0u;

	float imageWidth;

	float imageHeight;

	std::vector<Contour> contours;

	int pathIndex;

	int completedCount;

	int time;

	bool contourComplete;

	DirectX::XMFLOAT2 lastPoint;

	bool clearRequested;

	int stepsPerFrame;

	float lineWidth;

	float margin;

	bool showEpicycles;

	int epicycleLimit;

	bool showFrame;

	bool paused;

	std::atomic<bool> pendingReset;

	std::atomic<bool> pendingNext;

	std::atomic<bool> pendingPrev;
};
