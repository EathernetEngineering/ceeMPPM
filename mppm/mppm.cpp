/*
 * ceeMPPM
 * Copyright (C) 2025 2026 Chloe Eather
 *
 * This program is free software: you can redistribute it and/or modify it under the
 * terms of the GNU General Public License as published by the Free Software
 * Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT ANY
 * WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE. See the GNU General Public License for more
 * details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include <cee/mppm/mppm.h>
#include <cee/mppm/assetManager.h>
#include <cee/mppm/config.h>
#include <cee/mppm/rng.h>
#include <cee/core/except.h>
#include <cee/core/profiler.h>
#include <cee/gui/box.h>
#include <cee/gui/button.h>
#include <cee/gui/gui.h>
#include <cee/gui/image.h>
#include <cee/gui/plot.h>
#include <cee/gui/text.h>
#include <cee/log/sinks/consoleSink.h>
#include <cee/log/sinks/fileSink.h>
#include <cee/log/sinks/ringbufferSink.h>

#include <glad/egl.h>
#include <glad/gl.h>

#include <vips/vips.h>

#include <chrono>
#include <cstring>
#include <csignal>
#include <filesystem>
#include <fstream>

#include <getopt.h>
#include <xkbcommon/xkbcommon-keysyms.h>

namespace cee {
	static void PrintHelpMessage(const char *cmd);
	static void PrintVersion(const char *cmd);

	enum {
		ARG_LOGFILE = 1
	};

	static constexpr char g_OptString[] = "g:i:l:hv";
	static constexpr option g_LongOptions[] = {
		{ "help", no_argument, nullptr, 'h' },
		{ "version", no_argument, nullptr, 'v' },
		{ "logfile", required_argument, nullptr, ARG_LOGFILE },
		{ nullptr, 0, nullptr, 0 }
	};

	MPPM* MPPM::s_Instance = nullptr;

	MPPM::MPPM(int argc, char *argv[]) {
		ParseCommandLineArgs(argc, argv);
		PROFILE_SCOPE("Initialization");
		if (s_Instance) {
			std::fprintf(stderr, "More than one instance of cee::MPPM is not allowed.");
			throw core::UsageError("More than one instance of cee::MPPM is not allowed.");
		}
		s_Instance = this;

		if (m_LogFile.empty()) {
			m_LogFile = FindLogFileLocation();
		}

		m_StdoutSink = std::make_shared<log::sinks::ColorStdoutSink<std::mutex>>(m_LogLevel, "[%l][%n]: %v");
		// m_RingbufferSink = std::make_shared<log::sinks::RingBufferSink<std::mutex, 1024>>(m_LogLevel);
		m_FileSink = std::make_shared<log::sinks::FileSink<std::mutex>>(m_LogFile, m_LogLevel, "[%l][%n]: %v");

		m_Logger = std::make_unique<log::Logger>("MPPM", log::SinkIList{
					m_StdoutSink,
		//			m_RingbufferSink,
					m_FileSink
				});
		m_Logger->SetLevel(m_LogLevel);
		m_Logger->SetFlushLevel(log::Level::Trace);
		m_Logger->Debug("Using log file \'{}\'", m_LogFile);

		AssetManager::Init(m_Logger->GetDispatcher());

		rng<int>::Init();

		if (m_GfxBackend == platform::GfxContextType::PLATFORM_GFX_CONTEXT_NONE) {
#if CEE_PLATFORM_BUILD_DRM
			m_GfxBackend = platform::GfxContextType::PLATFORM_GFX_CONTEXT_DRM;
#else
			m_GfxBackend = platform::GfxContextType::PLATFORM_GFX_CONTEXT_X11;
#endif
		}

		if (m_GfxBackend == platform::GfxContextType::PLATFORM_GFX_CONTEXT_DRM) {
			m_Logger->Debug("Using DRM for rendering");
			m_GfxContext = platform::GraphicsContext::Create(platform::GfxContextType::PLATFORM_GFX_CONTEXT_DRM,
					m_Logger->GetDispatcher(), m_LogLevel);
		} else if (m_GfxBackend == platform::GfxContextType::PLATFORM_GFX_CONTEXT_X11) {
			m_Logger->Debug("Using X11 for rendering");
			m_GfxContext = platform::GraphicsContext::Create(platform::GfxContextType::PLATFORM_GFX_CONTEXT_X11,
					m_Logger->GetDispatcher(), m_LogLevel);
		} else {
			m_Logger->Error("No graphics backend detected!");
			throw core::UsageError("No graphics backend detected");
		}

		if (!m_GfxContext)
			throw core::InternalError("Failed to create graphics context");

		if (m_I2CBackend == platform::I2CContextType::PLATFORM_I2C_CONTEXT_NONE) {
#if CEE_PLATFORM_BUILD_I2C_HW
			m_I2CBackend = platform::I2CContextType::PLATFORM_I2C_CONTEXT_HW;
#else
			m_I2CBackend = platform::I2CContextType::PLATFORM_I2C_CONTEXT_MOCK;
#endif
		}

		if (m_I2CBackend == platform::I2CContextType::PLATFORM_I2C_CONTEXT_HW) {
			m_Logger->Debug("Using I2C interface {}", "/dev/i2c-0");
			m_I2CController = platform::I2CController::Create("/dev/i2c-0",
					platform::I2CContextType::PLATFORM_I2C_CONTEXT_HW,
					m_Logger->GetDispatcher(), m_LogLevel);
		} else if (m_I2CBackend == platform::I2CContextType::PLATFORM_I2C_CONTEXT_MOCK) {
			m_Logger->Debug("Using mock I2C interface");
			m_I2CController = platform::I2CController::Create("/dev/i2c-0",
					platform::I2CContextType::PLATFORM_I2C_CONTEXT_MOCK,
					m_Logger->GetDispatcher(), m_LogLevel);
		} else {
			m_Logger->Error("No I2C backend detected!");
			throw core::UsageError("No I2C backend detected");
		}

		if (!m_I2CController)
			throw core::InternalError("Failed to create I2C interface");

		m_GfxContext->Init();

		m_Adc = std::make_unique<platform::PCF8591>(m_I2CController, 0x48);

		g_log_set_default_handler([](const char *domain,
					GLogLevelFlags level,
					const char *message,
					void *userdata){
				reinterpret_cast<MPPM *>(userdata)->VipsLog(domain, level, message);
				}, this);

		if (VIPS_INIT(argv[0]))
			throw core::InternalError("Failed to start VIPS");

		m_InputManager = std::make_unique<platform::InputManager>(m_GfxContext.get(),
				m_Logger->GetDispatcher());

		auto cursor = AssetManager::OpenImage("images/cursor.bmp");
		m_InputManager->InitCursor(cursor.GetWidth(), cursor.GetHeight(),
				cursor.GetChannels(), cursor.GetChannelSize(),
				5.f, 5.f,
				cursor.GetPixels());

		if (gui::InitOpenGL(eglGetProcAddress) < 0)
			throw core::InternalError("Failed to initialize GUI backend");
		m_GUIApplication = std::make_unique<gui::Application>(gui::GUI_OPENGL_ES, m_Logger->GetDispatcher(), m_LogLevel);

		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	}

	MPPM::~MPPM() {
		m_Logger->Info("Shutting down...");
		m_GUIApplication.reset();
		m_InputManager.reset();
		vips_shutdown();
		m_GfxContext.reset();
		m_I2CController.reset();
		AssetManager::Shutdown();
		m_Logger->Info("Application successfully shut down...");
		m_Logger.reset();
	}

	int MPPM::Run() {
		SetSigHandlers();

		auto root = gui::Object::Create<gui::Box>();
		auto vbox = gui::Object::Create<gui::Box>();
		auto line1Box = gui::Object::Create<gui::Box>();
		auto line1GraphBox = gui::Object::Create<gui::Box>();
		auto line1TextBox = gui::Object::Create<gui::Box>();
		auto line1Plot = gui::Object::Create<gui::Plot>(
				gui::Color{ 0.1f, 1.0f, 0.1f, 1.0f });
		auto line1Num = gui::Object::Create<gui::Text>("167", 48,
				gui::Color{ 0.1f, 1.0f, 0.1f, 1.0f });
		auto line2Box = gui::Object::Create<gui::Box>();
		auto line2GraphBox = gui::Object::Create<gui::Box>();
		auto line2TextBox = gui::Object::Create<gui::Box>();
		auto line2Plot = gui::Object::Create<gui::Plot>(
				gui::Color{ 1.0f, 0.1f, 0.1f, 1.0f });
		auto line2Num = gui::Object::Create<gui::Text>("78/41", 48,
				gui::Color{ 1.0f, 0.1f, 0.1f, 1.0f });
		auto line3Box = gui::Object::Create<gui::Box>();
		auto line3GraphBox = gui::Object::Create<gui::Box>();
		auto line3TextBox = gui::Object::Create<gui::Box>();
		auto line3Plot = gui::Object::Create<gui::Plot>(
				gui::Color{ 0.5f, 0.2f, 0.2f, 1.0f });
		auto line3Num = gui::Object::Create<gui::Text>("(7)", 48,
				gui::Color{ 0.5f, 0.2f, 0.2f, 1.0f });
		auto button = gui::Object::Create<gui::Button>(70.f, 20.f,
				gui::HexToColor(0x18C014FF));
		auto buttonText = gui::Object::Create<gui::Text>("Capture", 11,
				gui::Color{ 1.0f, 1.1f, 1.0f, 1.0f });

		{
			PROFILE_SCOPE("Setup GUI");

			m_LeadII.resize(1000, 0.f);
			m_LeadIIPos = 0;
			m_Pres.resize(1000, 0.f);
			m_PresPos = 0;
			m_Osc.resize(1000, 0.f);
			m_OscPos = 0;

			root->SetDebugName("root");
			root->SetStackDirection(gui::Box::StackDirection::Horizontal);
			m_GUIApplication->SetRoot(root);

			vbox->SetDebugName("vbox");
			line1Box->SetDebugName("line1Box");
			line1GraphBox->SetDebugName("line1GraphBox");
			line1TextBox->SetDebugName("line1TextBox");
			line1Plot->SetDebugName("line1Graph");
			line1Num->SetDebugName("line1Num");
			line2Box->SetDebugName("line2Box");
			line2GraphBox->SetDebugName("line2GraphBox");
			line2TextBox->SetDebugName("line2TextBox");
			line2Plot->SetDebugName("line2Graph");
			line2Num->SetDebugName("line2Num");
			line3Box->SetDebugName("line3Box");
			line3GraphBox->SetDebugName("line3GraphBox");
			line3TextBox->SetDebugName("line3TextBox");
			line3Plot->SetDebugName("line3Graph");
			line3Num->SetDebugName("line3Num");
			button->SetDebugName("captureButton");
			buttonText->SetDebugName("captureText");
			
			vbox->SetStackDirection(gui::Box::StackDirection::Vertical);
			line1Box->SetStackDirection(gui::Box::StackDirection::Horizontal);
			line1GraphBox->SetStackDirection(gui::Box::StackDirection::Horizontal);
			line1TextBox->SetStackDirection(gui::Box::StackDirection::Horizontal);
			line2Box->SetStackDirection(gui::Box::StackDirection::Horizontal);
			line2GraphBox->SetStackDirection(gui::Box::StackDirection::Horizontal);
			line2TextBox->SetStackDirection(gui::Box::StackDirection::Horizontal);
			line3Box->SetStackDirection(gui::Box::StackDirection::Horizontal);
			line3GraphBox->SetStackDirection(gui::Box::StackDirection::Horizontal);
			line3TextBox->SetStackDirection(gui::Box::StackDirection::Horizontal);

			line1Box->Resize(620.f, 250.f);
			line1GraphBox->Resize(500.f, 250.f);
			line1TextBox->Resize(120.f, 250.f);
			line1Plot->ResizeData(1000);
			line2Box->Resize(620.f, 250.f);
			line2GraphBox->Resize(500.f, 250.f);
			line2TextBox->Resize(120.f, 250.f);
			line2Plot->ResizeData(1000);
			line3Box->Resize(620.f, 250.f);
			line3GraphBox->Resize(500.f, 250.f);
			line3TextBox->Resize(120.f, 250.f);
			line3Plot->ResizeData(1000);

			line1Plot->SetLineBreakWidth(10);
			line2Plot->SetLineBreakWidth(10);
			line3Plot->SetLineBreakWidth(10);

			button->SetCallback([](std::shared_ptr<const gui::Object> obj){
				s_Instance->Capture();
			});

			line1Plot->Show(true);
			line1Num->Show(true);
			line2Plot->Show(true);
			line2Num->Show(true);
			line3Plot->Show(true);
			line3Num->Show(true);
			button->Show(true);
			buttonText->Show(true);

			root->AddChild(vbox);
			vbox->AddChild(line1Box);
			line1Box->AddChild(line1GraphBox);
			line1Box->AddChild(line1TextBox);
			line1GraphBox->AddChild(line1Plot);
			line1TextBox->AddChild(line1Num);
			vbox->AddChild(line2Box);
			line2Box->AddChild(line2GraphBox);
			line2Box->AddChild(line2TextBox);
			line2GraphBox->AddChild(line2Plot);
			line2TextBox->AddChild(line2Num);
			vbox->AddChild(line3Box);
			line3Box->AddChild(line3GraphBox);
			line3Box->AddChild(line3TextBox);
			line3GraphBox->AddChild(line3Plot);
			line3TextBox->AddChild(line3Num);
			vbox->AddChild(button);
			button->AddChild(buttonText);
		}

		std::chrono::time_point start = std::chrono::high_resolution_clock::now();
		std::chrono::duration<size_t, std::micro> delta;

		m_Running = true;
		while (m_Running) {
			PROFILE_SCOPE("Main loop");

			float windowWidth = static_cast<float>(m_GfxContext->GetWidth());
			float windowHeight = static_cast<float>(m_GfxContext->GetHeight());

			line1Plot->SetData(m_LeadII.data(), m_LeadII.size());
			line1Plot->SetLineBreakPos(m_LeadIIPos);
			line2Plot->SetData(m_Pres.data(), m_Pres.size());
			line2Plot->SetLineBreakPos(m_PresPos);
			line3Plot->SetData(m_Osc.data(), m_Osc.size());
			line3Plot->SetLineBreakPos(m_OscPos);

			glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
			glClear(GL_COLOR_BUFFER_BIT);
			glViewport(0, 0, windowWidth, windowHeight);

			m_GUIApplication->BeginFrame({ 0.f, 0.f, windowWidth, windowHeight });
			m_GUIApplication->Render({ 0.f, 0.f, windowWidth, windowHeight });
			m_GUIApplication->EndFrame();

			m_InputManager->DrawCursor();
			m_GfxContext->SwapBuffers();

			PROFILER_FRAME_MARK();
			{
				using std::chrono::high_resolution_clock;
				PROFILE_SCOPE("Input");

				m_Adc->SendControl(0, false, platform::PCF8591::InputMode::SINGLE_ENDED, false);
				uint8_t adcCh0 = m_Adc->Read();
				m_LeadII[m_LeadIIPos++] = adcCh0 / 255.f;
				if (m_LeadIIPos == 1000) {
					m_LeadIIPos = 0;
				}
				m_Adc->SendControl(1, false, platform::PCF8591::InputMode::SINGLE_ENDED, false);
				uint8_t adcCh1 = m_Adc->Read();
				m_Pres[m_PresPos++] = adcCh1 / 255.f;
				if (m_PresPos == 1000) {
					m_PresPos = 0;
				}
				m_Adc->SendControl(2, false, platform::PCF8591::InputMode::SINGLE_ENDED, false);
				uint8_t adcCh2 = m_Adc->Read();
				m_Osc[m_OscPos++] = adcCh2 / 255.f;
				if (m_OscPos == 1000) {
					m_OscPos = 0;
				}

				m_InputManager->Update();

				while (m_InputManager->HasEvents()) {
					OnEvent(m_InputManager->Read());
				}

				delta = std::chrono::duration_cast<std::chrono::microseconds>(high_resolution_clock::now() - start);
				start = high_resolution_clock::now();
			}
		}

		return EXIT_SUCCESS;
	}

	void MPPM::Capture() {
		m_GfxContext->Capture();
	}

	void MPPM::OnEvent(const platform::Event &e) {
		std::visit(platform::EventVisitor{
				[this](const platform::event::MouseMoved &e){
					gui::MouseMovedEvent guiEvent(m_InputManager->GetCursorX(), m_InputManager->GetCursorY());
					m_GUIApplication->OnEvent(guiEvent);
				},
				[this](const platform::event::MouseMovedAbs &e){
					gui::MouseMovedEvent guiEvent(m_InputManager->GetCursorX(), m_InputManager->GetCursorY());
					m_GUIApplication->OnEvent(guiEvent);
				},
				[this](const platform::event::MouseButtonDown &e){
					gui::MouseButtonDownEvent guiEvent(static_cast<gui::MouseButton>(e.button),
							m_InputManager->GetCursorX(), m_InputManager->GetCursorY());
					m_GUIApplication->OnEvent(guiEvent);
				},
				[this](const platform::event::MouseButtonUp &e){
					gui::MouseButtonUpEvent guiEvent(static_cast<gui::MouseButton>(e.button),
							m_InputManager->GetCursorX(), m_InputManager->GetCursorY());
					m_GUIApplication->OnEvent(guiEvent);
				},
				[this](const platform::event::MouseScrolled &e){
					gui::MouseScrolledEvent guiEvent(e.x, e.y,
							m_InputManager->GetCursorX(), m_InputManager->GetCursorY());
					m_GUIApplication->OnEvent(guiEvent);
				},
				[this](const platform::event::KeyDown &e){
					if (e.keycode == XKB_KEY_q || e.keycode == XKB_KEY_Q) {
						m_Logger->Info("Q key pressed, exiting...");
						m_Running = false;
					} else {
						gui::KeyDownEvent guiEvent(static_cast<gui::Key>(e.keycode));
						m_GUIApplication->OnEvent(guiEvent);
					}
				},
				[this](const platform::event::KeyTyped &e){
					gui::KeyTypedEvent guiEvent(static_cast<gui::Key>(e.keycode));
					m_GUIApplication->OnEvent(guiEvent);
				},
				[this](const platform::event::KeyUp &e){
					gui::KeyUpEvent guiEvent(static_cast<gui::Key>(e.keycode));
					m_GUIApplication->OnEvent(guiEvent);
				},
				[this](const platform::event::KeyRepeat &e){
					gui::KeyRepeatEvent guiEvent(static_cast<gui::Key>(e.keycode), 0);
					m_GUIApplication->OnEvent(guiEvent);
				},
				[this](const platform::event::ApplicationExit &e){
					m_Running = false;
				},
				[](const platform::event::ApplicationEnter &e){},
				[](const platform::event::ApplicationLeave &e){},
				[](const platform::event::ApplicationFocus &e){},
				[](const platform::event::ApplicationUnfocus &e){},
				}, e);
	}

	void MPPM::SetSigHandlers() {
		PROFILE_FUNCTION();
		signal(SIGTERM, MPPM::SigHandler);
		signal(SIGTRAP, MPPM::SigHandler);
		signal(SIGINT, MPPM::SigHandler);
		signal(SIGHUP, MPPM::SigHandler);
		signal(SIGQUIT, MPPM::SigHandler);
	}

	static const char *SigMessageStart = "Recieved signal: ";
	static const char *SigMessageEnd = "... Shutting down.\n";
	static const char *OtherSigMessageStart = "Recieved other signal: ";
	static const char *OtherSigMessageEnd = "... Exiting\n";

	// This is not thread safe, there is still risk of race conditions, it is
	// okay for signals and probably will not catastrophically break.
	static void SigSafePrintMessage(int SIG, FILE *file, const char *start, const char *end) {
		write(fileno(file), start, strlen(start));
		const char *sigStr = strsignal(SIG);
		write(fileno(file), sigStr, strlen(sigStr));
		write(fileno(file), end, strlen(end));
	}

	void MPPM::SigHandler(int SIG) {
		switch (SIG) {
		case SIGTERM:
		case SIGTRAP:
		case SIGINT:
		case SIGHUP:
		case SIGQUIT:
			SigSafePrintMessage(SIG, stdout, SigMessageStart, SigMessageEnd);
			s_Instance->m_Running = false;
			break;
		default:
			SigSafePrintMessage(SIG, stderr, OtherSigMessageStart, OtherSigMessageEnd);
			exit(1);
			break;
		}
	}

	void MPPM::ParseCommandLineArgs(int argc, char *argv[]) {
		int opt;
		while ((opt = getopt_long(argc, argv, g_OptString, g_LongOptions, nullptr)) != -1) {
			switch (opt) {
			case 'g':
				if (strcmp(optarg, "drm") == 0) {
					m_GfxBackend = platform::GfxContextType::PLATFORM_GFX_CONTEXT_DRM;
				} else if (strcmp(optarg, "x11") == 0) {
					m_GfxBackend = platform::GfxContextType::PLATFORM_GFX_CONTEXT_X11;
				} else {
					std::fprintf(stderr, "Invalid graphics backend: %s\n", optarg);
					PrintHelpMessage(argv[0]);
				}
				break;
			case 'i':
				if (strcmp(optarg, "hw") == 0) {
					m_I2CBackend = platform::I2CContextType::PLATFORM_I2C_CONTEXT_HW;
				} else if (strcmp(optarg, "mock") == 0) {
					m_I2CBackend = platform::I2CContextType::PLATFORM_I2C_CONTEXT_MOCK;
				} else {
					std::fprintf(stderr, "Invalid i2c backend: %s\n", optarg);
					PrintHelpMessage(argv[0]);
				}
				break;
			case 'l': {
				std::string level = optarg;
				std::transform(level.begin(), level.end(), level.begin(),
						[](char c){ return std::tolower(c); });
				if (level.compare("debug") == 0) {
					m_LogLevel = log::Level::Debug;
				} else if (level.compare("trace") == 0) {
					m_LogLevel = log::Level::Trace;
				} else if (level.compare("info") == 0) {
					m_LogLevel = log::Level::Info;
				} else if (level.compare("warn") == 0 ||
						level.compare("warning") == 0) {
					m_LogLevel = log::Level::Warning;
				} else if (level.compare("warn") == 0 ||
						level.compare("warning") == 0) {
					m_LogLevel = log::Level::Error;
				} else if (level.compare("crit") == 0 ||
						level.compare("critical") == 0) {
					m_LogLevel = log::Level::Critical;
				} else {
					std::fprintf(stderr, "Invalid log level: %s\n", optarg);
					PrintHelpMessage(argv[0]);
				}
				} break;
			case ARG_LOGFILE: {
				m_LogFile = optarg;
				break;
			}
			case 'h':
				PrintHelpMessage(argv[0]);
				break;
			case 'v':
				PrintVersion(argv[0]);
				break;
			default:
				PrintHelpMessage(argv[0]);
				break;
			}
		}
	}

	std::string MPPM::FindLogFileLocation() {
		constexpr std::string_view fileName = "ceeMPPM.log";
		const std::string tmpDir = std::filesystem::temp_directory_path().string();
		const std::string tmpFile = tmpDir + '/' + std::string(fileName);
		const char *home = getenv("HOME");
		if (!home || std::strlen(home) == 0) {
			return std::string(tmpFile);
		}

		std::string path(home);
		path.append("/.local/share/cee/mppm/");
		path.append(fileName);

		if (!std::filesystem::exists(path)) {
			std::error_code ec;
			std::filesystem::create_directories(std::filesystem::path(path).parent_path(), ec);
			if (ec.value())
				return tmpFile;
		}

		std::ofstream testFile(path, std::ios::out | std::ios::trunc);
		if (!testFile)
			return tmpFile;

		return path;
	}

	void MPPM::VipsLog(const char *domain, GLogLevelFlags level, const char *message) {
		switch (level & G_LOG_LEVEL_MASK) {
			case G_LOG_LEVEL_DEBUG:
				m_Logger->Trace(message);
				break;

			case G_LOG_LEVEL_INFO:
				m_Logger->Debug(message);
				break;

			case G_LOG_LEVEL_MESSAGE:
				m_Logger->Info(message);
				break;

			case G_LOG_LEVEL_WARNING:
				m_Logger->Warning(message);
				break;

			case G_LOG_LEVEL_ERROR:
				m_Logger->Error(message);
				break;

			case G_LOG_LEVEL_CRITICAL:
				m_Logger->Critical(message);
				break;
		}
	}

	static void PrintHelpMessage(const char *cmd) {
		std::printf("Usage: %s [options]\n", cmd);
		std::printf("Options:\n");
		std::printf("  -g <backend>     Select graphics backend. {drm|x11} default: drm\n");
		std::printf("  -h, --help       Show this help message and exit\n");
		std::printf("  -i <backend>     Select i2c backend. {hw|mock} default: hw\n");
		std::printf("  -l <level>       Set log level (default: info)\n");
		std::printf("                   { trace | debug | info | warn | error }\n");
		std::printf("  --logfile=<file> Set log file location.");
		std::printf("                   default: $HOME/.local/share/cee/ceeMPPM.log\n");
		std::printf("  -v, --version    Show version information and exit\n");
		std::exit(0);
	}

	static void PrintVersion(const char *cmd) {
		(void)cmd; // Supress unused warning
		std::printf("ceeMPPM version %d.%d\n", MPPM_VERSION_MAJOR, MPPM_VERSION_MINOR);
		std::exit(0);
	}
}

