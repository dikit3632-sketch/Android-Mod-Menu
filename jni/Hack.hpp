#pragma once
#include <string>

namespace Hack {
    // ---- visual ----
    extern bool  esp_on, esp_box, esp_name, esp_dist_txt, esp_line, esp_hp;
    extern float esp_dist;
    extern float col[4];

    // ---- player ----
    extern bool  speed_on, freeze_on, fly_on, god_on, inf_jump;
    extern float speed_val, fly_val;

    // ---- transport ----
    extern bool  veh_esp_on, veh_name;
    extern int   veh_idx;
    extern std::string veh_status;

    // ---- world ----
    extern bool  fov_on, time_on, gravity_on;
    extern float fov_val, time_val, grav_val;

    // ---- state ----
    extern int   class_idx;
    extern std::string status;
    extern bool  have_saved;
    extern float saved[3];

    void Tick();
    void DumpClasses();
    int  candidates();
    std::string candidate(int i);

    void SetMe();
    bool HaveMe();
    void SavePos();
    void LoadPos();
    void TpToVehicle();
    void DumpVehicles();
    int  vehCount();
    std::string vehName(int i);
}
