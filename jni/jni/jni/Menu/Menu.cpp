#include "Menu.hpp"
#include "imgui.h"
#include "../Hack.hpp"
#include <cstdio>

static char key_hint[64] = "3 finger tap / volume";

static void tab_visual() {
    ImGui::Checkbox("ESP", &Hack::esp_on);
    ImGui::Checkbox("boxes", &Hack::esp_box);
    ImGui::Checkbox("names", &Hack::esp_name);
    ImGui::Checkbox("distance", &Hack::esp_dist_txt);
    ImGui::Checkbox("tracers", &Hack::esp_line);
    ImGui::Checkbox("health bar", &Hack::esp_hp);
    ImGui::SliderFloat("range", &Hack::esp_dist, 50.f, 2000.f);
    ImGui::ColorEdit4("color", Hack::col, ImGuiColorEditFlags_NoInputs);
}

static void tab_player() {
    ImGui::Text("status: %s", Hack::HaveMe() ? "locked" : "not locked");
    if (ImGui::Button("lock me")) Hack::SetMe();
    ImGui::SameLine();
    if (ImGui::Button("save pos")) Hack::SavePos();
    ImGui::SameLine();
    if (ImGui::Button("teleport")) Hack::LoadPos();

    ImGui::Separator();
    ImGui::Checkbox("speed", &Hack::speed_on);
    ImGui::SliderFloat("speed x", &Hack::speed_val, 1.f, 8.f);
    ImGui::Checkbox("godmode (hp)", &Hack::god_on);
    ImGui::Checkbox("jump boost", &Hack::inf_jump);
    ImGui::Checkbox("freeze", &Hack::freeze_on);
    ImGui::Separator();
    ImGui::Checkbox("fly (camera)", &Hack::fly_on);
    ImGui::SliderFloat("fly dist", &Hack::fly_val, 1.f, 20.f);
}

static void tab_veh() {
    ImGui::Checkbox("vehicle ESP", &Hack::veh_esp_on);
    ImGui::Checkbox("vehicle names", &Hack::veh_name);
    if (ImGui::Button("scan vehicles")) Hack::DumpVehicles();
    ImGui::SameLine();
    ImGui::Text("found: %d", Hack::vehCount());
    int n = Hack::vehCount();
    if (n > 0) {
        const char* cur = Hack::vehName(Hack::veh_idx).c_str();
        if (ImGui::BeginCombo("vehicle class", cur)) {
            for (int i = 0; i < n; ++i) {
                bool sel = (i == Hack::veh_idx);
                if (ImGui::Selectable(Hack::vehName(i).c_str(), sel)) Hack::veh_idx = i;
                if (sel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
    }
    if (ImGui::Button("teleport to vehicle")) Hack::TpToVehicle();
    ImGui::Text("veh: %s", Hack::veh_status.c_str());
}

static void tab_world() {
    ImGui::Checkbox("fov override", &Hack::fov_on);
    ImGui::SliderFloat("fov", &Hack::fov_val, 40.f, 140.f);
    ImGui::Checkbox("time scale", &Hack::time_on);
    ImGui::SliderFloat("time", &Hack::time_val, 0.1f, 3.f);
    ImGui::Checkbox("gravity", &Hack::gravity_on);
    ImGui::SliderFloat("gravity y", &Hack::grav_val, -30.f, 10.f);
}

static void tab_classes() {
    if (ImGui::Button("scan player classes")) Hack::DumpClasses();
    ImGui::SameLine();
    ImGui::Text("found: %d", Hack::candidates());
    int n = Hack::candidates();
    if (n > 0) {
        const char* cur = Hack::candidate(Hack::class_idx).c_str();
        if (ImGui::BeginCombo("player class", cur)) {
            for (int i = 0; i < n; ++i) {
                bool sel = (i == Hack::class_idx);
                if (ImGui::Selectable(Hack::candidate(i).c_str(), sel)) Hack::class_idx = i;
                if (sel) ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
    } else {
        ImGui::TextWrapped("scan, потом выбери класс с 'Player' в имени");
    }
    ImGui::Separator();
    ImGui::Text("status: %s", Hack::status.c_str());
}

void DrawMenu() {
    Hack::Tick();

    ImGui::SetNextWindowSize(ImVec2(460, 430), ImGuiCond_FirstUseEver);
    ImGui::Begin("BRMenu", nullptr, ImGuiWindowFlags_NoCollapse);
    ImGui::Text("status: %s", Hack::status.c_str());
    ImGui::Separator();

    if (ImGui::BeginTabBar("tabs")) {
        if (ImGui::BeginTabItem("visual"))   { tab_visual();   ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("player"))   { tab_player();   ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("transport")){ tab_veh();      ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("world"))    { tab_world();    ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("classes"))  { tab_classes();  ImGui::EndTabItem(); }
        if (ImGui::BeginTabItem("config")) {
            ImGui::InputText("gesture", key_hint, sizeof key_hint);
            ImGui::Text("BRMenu 1.1");
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
    ImGui::End();
}
