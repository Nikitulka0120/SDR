#include "sdr_ui.h"
#include "sdr_settings_panel.h"

#include <iostream>
#include <algorithm>

// imgui
#include <GL/glew.h>
#include <SDL2/SDL.h>

#include "backends/imgui_impl_opengl3.h"
#include "backends/imgui_impl_sdl2.h"
#include "imgui.h"
#include "implot.h"

static void SetupStyle(bool dark)
{
    ImGuiStyle &style = ImGui::GetStyle();

    // Скругления
    style.WindowRounding = 5.0f;
    style.ChildRounding = 4.0f;
    style.FrameRounding = 4.0f;
    style.PopupRounding = 4.0f;
    style.ScrollbarRounding = 4.0f;
    style.GrabRounding = 3.0f;
    style.TabRounding = 4.0f;

    // Отступы и границы
    style.WindowPadding = ImVec2(10.0f, 10.0f);
    style.FramePadding = ImVec2(6.0f, 4.0f);
    style.ItemSpacing = ImVec2(8.0f, 6.0f);
    style.ItemInnerSpacing = ImVec2(6.0f, 4.0f);
    style.WindowBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;
    style.PopupBorderSize = 1.0f;

    if (dark)
    {
        ImGui::StyleColorsDark(&style);
        ImPlot::StyleColorsDark();

        ImVec4 *colors = style.Colors;
        colors[ImGuiCol_WindowBg] = ImVec4(0.11f, 0.12f, 0.14f, 1.00f);
        colors[ImGuiCol_Header] = ImVec4(0.20f, 0.25f, 0.32f, 0.60f);
        colors[ImGuiCol_HeaderHovered] = ImVec4(0.26f, 0.35f, 0.47f, 0.80f);
        colors[ImGuiCol_HeaderActive] = ImVec4(0.28f, 0.40f, 0.55f, 1.00f);
        colors[ImGuiCol_Button] = ImVec4(0.20f, 0.26f, 0.35f, 0.70f);
        colors[ImGuiCol_ButtonHovered] = ImVec4(0.26f, 0.36f, 0.50f, 1.00f);
        colors[ImGuiCol_ButtonActive] = ImVec4(0.32f, 0.45f, 0.62f, 1.00f);
        colors[ImGuiCol_FrameBg] = ImVec4(0.16f, 0.18f, 0.22f, 1.00f);
        colors[ImGuiCol_FrameBgHovered] = ImVec4(0.22f, 0.25f, 0.31f, 1.00f);
        colors[ImGuiCol_FrameBgActive] = ImVec4(0.26f, 0.31f, 0.39f, 1.00f);
        colors[ImGuiCol_Tab] = ImVec4(0.16f, 0.19f, 0.24f, 0.86f);
        colors[ImGuiCol_TabHovered] = ImVec4(0.28f, 0.38f, 0.52f, 0.80f);
        colors[ImGuiCol_TabSelected] = ImVec4(0.22f, 0.30f, 0.42f, 1.00f);
        colors[ImGuiCol_TabDimmed] = ImVec4(0.12f, 0.14f, 0.18f, 0.97f);
        colors[ImGuiCol_TabDimmedSelected] = ImVec4(0.16f, 0.22f, 0.30f, 1.00f);
        colors[ImGuiCol_TitleBg] = ImVec4(0.10f, 0.11f, 0.13f, 1.00f);
        colors[ImGuiCol_TitleBgActive] = ImVec4(0.16f, 0.22f, 0.31f, 1.00f);
    }
    else
    {
        ImGui::StyleColorsLight(&style);
        ImPlot::StyleColorsLight();
    }
}

void run_gui(PlotData &plot_data, AppSettings &settings)
{
    // инициализация sdl
    SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER);
    SDL_Window *window = SDL_CreateWindow(
        "SDR Signal Inspector & Constellation", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1200, 800, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    SDL_GLContext gl_context = SDL_GL_CreateContext(window);

    // Инициализация контекста Dear Imgui
    ImGui::CreateContext();
    ImPlot::CreateContext();

    ImGuiIO &io = ImGui::GetIO();
    (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Включить Keyboard Controls
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;  // Включить Gamepad Controls
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;     // Включить Docking

    ImGui_ImplSDL2_InitForOpenGL(window, gl_context);
    ImGui_ImplOpenGL3_Init("#version 330");

    SetupStyle(settings.dark_theme);

    bool gui_running = true;
    while (gui_running)
    {
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            ImGui_ImplSDL2_ProcessEvent(&event);
            if (event.type == SDL_QUIT)
            {
                gui_running = false;
            }
        }

        // F1 hotkey toggle settings
        if (ImGui::IsKeyPressed(ImGuiKey_F1, false))
        {
            settings.show_settings_panel = !settings.show_settings_panel;
        }

        int read_idx = plot_data.ready_idx.load(std::memory_order_acquire);
        size_t num_points = plot_data.count[read_idx];
        const float *i_ptr = plot_data.i_samples[read_idx];
        const float *q_ptr = plot_data.q_samples[read_idx];

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();
        ImGui::DockSpaceOverViewport(0, nullptr, ImGuiDockNodeFlags_None);

        // Панель настроек
        render_settings_panel(settings, &settings.show_settings_panel);

        size_t num_syms = plot_data.sym_count[read_idx];
        const float *sym_i_ptr = plot_data.sym_i[read_idx];
        const float *sym_q_ptr = plot_data.sym_q[read_idx];
        size_t num_ted = plot_data.ted_count[read_idx];
        const float *ted_ptr = plot_data.ted_errors[read_idx];
        const float *ted_raw_ptr = plot_data.ted_raw_errors[read_idx];

        // Окно Созвездия (Constellation)
        ImGui::Begin("Raw / Filtered IQ");
        if (ImPlot::BeginPlot("##RawScatter", ImVec2(-1, -1), ImPlotFlags_Crosshairs))
        {
            ImPlot::SetupAxes("I", "Q");
            ImPlot::SetupAxesLimits(-settings.constellation_scale, settings.constellation_scale,
                                    -settings.constellation_scale, settings.constellation_scale, ImPlotCond_Once);
            if (num_points > 0)
            {
                ImPlotSpec spec;
                spec.Marker = ImPlotMarker_Circle;
                spec.MarkerSize = settings.marker_size;
                ImPlot::PlotScatter("Raw Stream", i_ptr, q_ptr, static_cast<int>(num_points), spec);
            }
            ImPlot::EndPlot();
        }
        ImGui::End();

        // Синхронизированные символы
        ImGui::Begin("Synchronized Symbols (Constellation)");
        if (ImPlot::BeginPlot("##SyncScatter", ImVec2(-1, -1), ImPlotFlags_Crosshairs))
        {
            ImPlot::SetupAxes("In-Phase (I)", "Quadrature (Q)");
            ImPlot::SetupAxesLimits(-settings.constellation_scale, settings.constellation_scale,
                                    -settings.constellation_scale, settings.constellation_scale, ImPlotCond_Once);
            if (num_syms > 0)
            {
                ImPlotSpec spec;
                spec.Marker = ImPlotMarker_Circle;
                spec.MarkerSize = settings.marker_size + 1.5f; // сделаем точки чуть крупнее
                ImPlot::PlotScatter("Recovered Symbols", sym_i_ptr, sym_q_ptr, static_cast<int>(num_syms), spec);
            }
            ImPlot::EndPlot();
        }
        ImGui::End();

        // Окно Временной формы (Waveform)
        ImGui::Begin("Waveform (Time Domain)");
        if (ImPlot::BeginPlot("##TimeDomain", ImVec2(-1, -1), ImPlotFlags_Crosshairs))
        {
            ImPlot::SetupAxes("Sample Index", "Amplitude [ADC Units]");
            if (settings.autoscale_waveform)
            {
                ImPlot::SetupAxisLimits(ImAxis_Y1, -settings.waveform_scale, settings.waveform_scale, ImPlotCond_Always);
            }
            else
            {
                ImPlot::SetupAxisLimits(ImAxis_Y1, -settings.waveform_scale, settings.waveform_scale, ImPlotCond_Once);
            }

            if (num_points > 0)
            {
                if (settings.show_i)
                {
                    ImPlotSpec spec_i;
                    spec_i.LineWeight = settings.line_weight;
                    ImPlot::PlotLine("I Component", i_ptr, static_cast<int>(num_points), 1.0, 0.0, spec_i);
                }
                if (settings.show_q)
                {
                    ImPlotSpec spec_q;
                    spec_q.LineWeight = settings.line_weight;
                    ImPlot::PlotLine("Q Component", q_ptr, static_cast<int>(num_points), 1.0, 0.0, spec_q);
                }
            }
            ImPlot::EndPlot();
        }
        ImGui::End();

        // Окно ошибки временной синхронизации (TED)
        ImGui::Begin("TED Timing Error");
        if (ImPlot::BeginPlot("##TedError", ImVec2(-1, -1), ImPlotFlags_Crosshairs))
        {
            ImPlot::SetupAxes("Packet Index", "Error [samples]");
            ImPlot::SetupAxisLimits(ImAxis_Y1, -6.0, 6.0, ImPlotCond_Once);
            if (num_ted > 0)
            {
                ImPlotSpec spec_raw;
                spec_raw.LineWeight = settings.line_weight;
                ImPlot::PlotLine("TED Error (raw)", ted_raw_ptr, static_cast<int>(num_ted), 1.0, 0.0, spec_raw);

                ImPlotSpec spec_int;
                spec_int.LineWeight = settings.line_weight;
                spec_int.Marker = ImPlotMarker_Circle;
                spec_int.MarkerSize = settings.marker_size;
                ImPlot::PlotLine("TED Error (rounded)", ted_ptr, static_cast<int>(num_ted), 1.0, 0.0, spec_int);
            }
            ImPlot::EndPlot();
        }
        ImGui::End();

        // Отправка на рендер
        ImGui::Render();
        glClearColor(0.08f, 0.09f, 0.10f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        SDL_GL_SwapWindow(window);
    }

    // Закрываем приложение безопасно
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplSDL2_Shutdown();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
    SDL_GL_DeleteContext(gl_context);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
