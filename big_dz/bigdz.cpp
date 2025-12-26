#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <utility>
#include <vector>

namespace cfg {
constexpr double kAltStartM = 500.0;          
constexpr double kAltFinishM = 8000.0;        
constexpr double kVStartKmh = 330.0;          
constexpr double kVFinishKmh = 900.0;         
constexpr double kMassKg = 98'000.0;          
constexpr double kWingAreaM2 = 201.0;         
constexpr int    kEngineCount = 3;
constexpr double kThrustPercent = 110.0;   
constexpr int    kGridN = 10;                 
constexpr double kG = 9.81;
constexpr double kDegPerRad = 57.29577951308232;   
constexpr double kMaxVerticalSpeed = 10.0;         
constexpr double kMaxClimbAngleDeg = 15.0;         
constexpr double kMinClimbSpeedKmh = 320.0;        
constexpr double kInf = 1e18;
}


enum class Criterion : int {
    MinTime = 1,   
    MinFuel = 2    
};

enum class StepType : int {
    Accel = 1,        
    Climb = 2,       
    AccelClimb = 3    
};


struct AtmosPoint {
    double alt_m;
    double rho;
    double a_sound;
    double T; 
};

// Таблица
static constexpr AtmosPoint kAtmosTable[] = {
    {0.0,     1.22500, 340.294, 288.150},
    {500.0,   1.16727, 338.370, 284.900},
    {1000.0,  1.11166, 336.435, 281.651},
    {2000.0,  1.00655, 332.532, 275.154},
    {3000.0,  0.90254, 328.584, 268.659},
    {4000.0,  0.81935, 324.589, 262.166},
    {5000.0,  0.73643, 320.545, 255.676},
    {6000.0,  0.66011, 316.452, 249.187},
    {7000.0,  0.59002, 312.306, 242.700},
    {8000.0,  0.52678, 308.105, 236.215},
    {9000.0,  0.46706, 303.848, 229.733},
    {10000.0, 0.41351, 299.532, 223.252},
    {11000.0, 0.36480, 295.154, 216.774}
};

constexpr int kAtmosN = static_cast<int>(sizeof(kAtmosTable) / sizeof(kAtmosTable[0]));

static double lerp(double x, double x0, double x1, double y0, double y1) {
    if (std::fabs(x1 - x0) < 1e-12) return y0;
    return y0 + (x - x0) * (y1 - y0) / (x1 - x0);
}

static void atmosphere(double alt_m, double& rho, double& a_sound) {
    if (alt_m <= kAtmosTable[0].alt_m) {
        rho = kAtmosTable[0].rho;
        a_sound = kAtmosTable[0].a_sound;
        return;
    }
    if (alt_m >= kAtmosTable[kAtmosN - 1].alt_m) {
        rho = kAtmosTable[kAtmosN - 1].rho;
        a_sound = kAtmosTable[kAtmosN - 1].a_sound;
        return;
    }

    for (int i = 0; i < kAtmosN - 1; ++i) {
        const auto& p0 = kAtmosTable[i];
        const auto& p1 = kAtmosTable[i + 1];
        if (alt_m >= p0.alt_m && alt_m < p1.alt_m) {
            rho = lerp(alt_m, p0.alt_m, p1.alt_m, p0.rho, p1.rho);
            a_sound = lerp(alt_m, p0.alt_m, p1.alt_m, p0.a_sound, p1.a_sound);
            return;
        }
    }
    rho = kAtmosTable[0].rho;
    a_sound = kAtmosTable[0].a_sound;
}

static bool isInFlightEnvelope(double alt_m, double v_kmh) {
    if (v_kmh < 200.0 || v_kmh > 1100.0) return false;
    if (alt_m < 0.0 || alt_m > 11000.0) return false;

    double rho = 0.0, a = 0.0;
    atmosphere(alt_m, rho, a);

    const double mach = (v_kmh / 3.6) / a;
    if (mach > 1.04) return false;

    return true;
}

//Аэродинамика

constexpr double kCY0 = -0.08;
constexpr double kCY1 = 0.075;

static double dragCoeffFromAlphaDeg(double alpha_deg) {
    alpha_deg = std::clamp(alpha_deg, 0.0, 10.0);

    constexpr double kCx0 = 0.022;
    constexpr double kInduced = 0.035;

    const double cy = kCY0 + kCY1 * alpha_deg;
    double cx = kCx0 + kInduced * cy * cy;

    // Нижняя граница
    if (cx < 0.025) cx = 0.025;
    return cx;
}

static double thrustOneEngineNominal(double alt_m, double mach) {
    const double alt_km = alt_m / 1000.0;
    constexpr double kSeaLevelNominalN = 58860.0; 

    double alt_factor = 1.0;
    if (alt_km <= 0.0) {
        alt_factor = 1.0;
    } else if (alt_km >= 11.0) {
        alt_factor = 0.50;
    } else {
        alt_factor = 1.0 - 0.50 * std::pow(alt_km / 11.0, 0.7);
    }

    double mach_factor = 0.88 + 0.24 * mach;
    if (mach_factor > 1.08) mach_factor = 1.08;

    return kSeaLevelNominalN * alt_factor * mach_factor;
}

static double totalThrustN(double alt_m, double v_ms) {
    double rho = 0.0, a = 0.0;
    atmosphere(alt_m, rho, a);

    const double mach = v_ms / a;
    const double one = thrustOneEngineNominal(alt_m, mach);

    return one * cfg::kEngineCount * (cfg::kThrustPercent / 100.0);
}

static double specificFuelConsumption(double alt_m, double v_ms, double power_setting) {
    double rho = 0.0, a = 0.0;
    atmosphere(alt_m, rho, a);

    const double mach = v_ms / a;
    const double alt_km = alt_m / 1000.0;

    constexpr double kCpBase = 0.72;

    double regime_factor = 1.0;
    if (power_setting >= 1.0) {
        regime_factor = 1.0 + 0.45 * std::pow(power_setting - 1.0, 1.2);
    } else if (power_setting >= 0.88) {
        regime_factor = 0.92 - 0.02 * (power_setting - 0.88) / 0.12;
    } else if (power_setting >= 0.70) {
        regime_factor = 0.92 + 0.12 * std::pow((0.88 - power_setting) / 0.18, 1.1);
    } else {
        regime_factor = 1.18;
    }

    const double altitude_factor = 1.0 - 0.07 * std::min(1.0, alt_km / 11.0);
    const double mach_factor = 1.0 + 0.14 * std::max(0.0, mach - 0.5);

    const double cp = kCpBase * regime_factor * altitude_factor * mach_factor;
    return cp / cfg::kG;
}

static double estimateAlphaDeg(double alt_m, double v_ms, double mass_kg) {
    double rho = 0.0, a = 0.0;
    atmosphere(alt_m, rho, a);

    const double thrust = totalThrustN(alt_m, v_ms);
    const double q = 0.5 * rho * v_ms * v_ms;

    if (q < 100.0) return 8.0;

    double alpha_deg = (mass_kg * cfg::kG - thrust / cfg::kDegPerRad - kCY0 * q * cfg::kWingAreaM2)
                       / (kCY1 * q * cfg::kWingAreaM2);

    return std::clamp(alpha_deg, 0.0, 10.0);
}


struct SegmentResult {
    double time_s = cfg::kInf;
    double fuel_kg = cfg::kInf;
    bool valid = false;
};

static SegmentResult makeInvalidSegment() {
    return SegmentResult{};
}

static SegmentResult computeAccelSegment(double alt_m,
                                        double v1_ms,
                                        double v2_ms,
                                        double mass_kg,
                                        double power_setting) {
    SegmentResult out = makeInvalidSegment();

    if (!isInFlightEnvelope(alt_m, v1_ms * 3.6) || !isInFlightEnvelope(alt_m, v2_ms * 3.6)) {
        return out;
    }

    const double v_avg = 0.5 * (v1_ms + v2_ms);
    const double alpha_deg = estimateAlphaDeg(alt_m, v_avg, mass_kg);
    const double alpha_rad = alpha_deg / cfg::kDegPerRad;

    const double thrust_max = totalThrustN(alt_m, v_avg);
    const double thrust_used = thrust_max * power_setting;

    double rho = 0.0, a = 0.0;
    atmosphere(alt_m, rho, a);
    const double q = 0.5 * rho * v_avg * v_avg;

    const double cx = dragCoeffFromAlphaDeg(alpha_deg);
    const double drag = cx * q * cfg::kWingAreaM2;

    const double dVdt = (thrust_used * std::cos(alpha_rad) - drag) / mass_kg;
    if (dVdt <= 0.01) return out;

    const double dt = (v2_ms - v1_ms) / dVdt;
    if (dt > 1000.0 || dt <= 0.0) return out;

    const double c_p = specificFuelConsumption(alt_m, v_avg, power_setting);
    const double fuel = c_p * thrust_used * dt / 3600.0;

    out.time_s = dt;
    out.fuel_kg = fuel;
    out.valid = true;
    return out;
}

static SegmentResult computeClimbSegment(double alt1_m,
                                        double alt2_m,
                                        double v_ms,
                                        double mass_kg,
                                        double power_setting,
                                        double max_vy_factor) {
    SegmentResult out = makeInvalidSegment();

    if (v_ms * 3.6 < cfg::kMinClimbSpeedKmh) return out;
    if (!isInFlightEnvelope(alt1_m, v_ms * 3.6) || !isInFlightEnvelope(alt2_m, v_ms * 3.6)) {
        return out;
    }

    const double alt_avg = 0.5 * (alt1_m + alt2_m);
    const double alpha_deg = estimateAlphaDeg(alt_avg, v_ms, mass_kg);

    const double thrust_max = totalThrustN(alt_avg, v_ms);
    const double thrust_used = thrust_max * power_setting;

    double rho = 0.0, a = 0.0;
    atmosphere(alt_avg, rho, a);
    const double q = 0.5 * rho * v_ms * v_ms;

    const double cx = dragCoeffFromAlphaDeg(alpha_deg);
    const double drag = cx * q * cfg::kWingAreaM2;

    const double excess = thrust_used - drag;
    if (excess <= 0.0) return out;

    const double theta_max_rad = cfg::kMaxClimbAngleDeg / cfg::kDegPerRad;
    const double sin_theta = std::min(excess / (mass_kg * cfg::kG), std::sin(theta_max_rad));
    if (sin_theta <= 0.005) return out;

    double vy = v_ms * sin_theta;

    const double vy_limit = cfg::kMaxVerticalSpeed * max_vy_factor;
    if (vy > vy_limit) vy = vy_limit;

    const double dt = (alt2_m - alt1_m) / vy;
    if (dt <= 0.0 || dt > 2000.0) return out;

    const double c_p = specificFuelConsumption(alt_avg, v_ms, power_setting);
    const double fuel = c_p * thrust_used * dt / 3600.0;

    out.time_s = dt;
    out.fuel_kg = fuel;
    out.valid = true;
    return out;
}

static SegmentResult computeAccelClimbSegment(double alt1_m,
                                             double alt2_m,
                                             double v1_ms,
                                             double v2_ms,
                                             double mass_kg,
                                             double power_setting,
                                             double max_vy_factor) {
    SegmentResult out = makeInvalidSegment();

    const double v_avg = 0.5 * (v1_ms + v2_ms);
    const double alt_avg = 0.5 * (alt1_m + alt2_m);

    if (v_avg * 3.6 < (cfg::kMinClimbSpeedKmh * 0.95)) return out;
    if (!isInFlightEnvelope(alt1_m, v1_ms * 3.6) || !isInFlightEnvelope(alt2_m, v2_ms * 3.6)) {
        return out;
    }

    const SegmentResult accel = computeAccelSegment(alt_avg, v1_ms, v2_ms, mass_kg, power_setting);
    const SegmentResult climb = computeClimbSegment(alt1_m, alt2_m, v_avg, mass_kg, power_setting, max_vy_factor);
    if (!accel.valid || !climb.valid) return out;

    const double dH = alt2_m - alt1_m;
    const double dV_kmh = (v2_ms - v1_ms) * 3.6;

    const double time_for_climb = dH / 5.0;
    const double time_for_accel = std::fabs(dV_kmh) / 15.0;
    const double dt = std::max(time_for_climb, time_for_accel);

    if (dt <= 0.0 || dt > 3000.0) return out;

    const double vy = dH / dt;
    const double vy_limit = cfg::kMaxVerticalSpeed * max_vy_factor * 1.2;

    if (vy < 0.3 || vy > vy_limit) return out;

    const double dVdt = (v2_ms - v1_ms) / dt;
    if (std::fabs(dVdt) > 5.0) return out;

    const double thrust_max = totalThrustN(alt_avg, v_avg);
    const double thrust_used = thrust_max * power_setting;

    const double c_p = specificFuelConsumption(alt_avg, v_avg, power_setting);
    const double fuel = c_p * thrust_used * dt / 3600.0;

    out.time_s = dt;
    out.fuel_kg = fuel;
    out.valid = true;
    return out;
}

// траектория

struct TrajectoryResult {
    std::vector<std::pair<double, double>> path;   
    std::vector<StepType> steps;                  
    std::vector<double> segment_times_s;
    std::vector<double> segment_fuels_kg;

    double total_time_s = 0.0;
    double total_fuel_kg = 0.0;
    double avg_vy_ms = 0.0;

    int used_accel = 0;
    int used_climb = 0;
    int used_accel_climb = 0;

    std::string name;
};

//вывод CSV

static void writeMatrixCsv(const std::string& filename,
                           const std::vector<double>& alt_grid,
                           const std::vector<double>& v_grid_kmh,
                           const std::vector<std::vector<double>>& m) {
    std::ofstream csv(filename);
    csv << "H/V";
    for (double v : v_grid_kmh) csv << "," << v;
    csv << "\n";

    for (std::size_t i = 0; i < alt_grid.size(); ++i) {
        csv << alt_grid[i];
        for (std::size_t j = 0; j < v_grid_kmh.size(); ++j) {
            csv << ",";
            if (m[i][j] < 1e8) csv << m[i][j];
        }
        csv << "\n";
    }
}

static void writeTrajectoryCsv(const std::string& filename,
                               const std::vector<std::pair<double, double>>& path,
                               const std::vector<StepType>& steps,
                               const std::vector<double>& seg_times,
                               const std::vector<double>& seg_fuels) {
    std::ofstream csv(filename);
    csv << "Point,H_m,V_kmh,Maneuver,Segment_time_s,Segment_fuel_kg\n";

    for (std::size_t k = 0; k < path.size(); ++k) {
        csv << (k + 1) << "," << path[k].first << "," << path[k].second << ",";

        if (k == 0) {
            csv << "START,0,0\n";
            continue;
        }

        std::string step_str;
        if (steps[k] == StepType::Accel) step_str = "ACCEL";
        else if (steps[k] == StepType::Climb) step_str = "CLIMB";
        else step_str = "ACCEL+CLIMB";

        csv << step_str << "," << seg_times[k - 1] << "," << seg_fuels[k - 1] << "\n";
    }
}

static void printMatrix(const std::string& title,
                        const std::vector<double>& alt_grid,
                        const std::vector<double>& v_grid_kmh,
                        const std::vector<std::vector<double>>& m,
                        bool as_int = true) {
    std::cout << title << "\n";
    std::cout << "     V->";
    for (double v : v_grid_kmh) std::cout << std::setw(7) << static_cast<int>(v);
    std::cout << "\nH\n";

    for (std::size_t i = 0; i < alt_grid.size(); ++i) {
        std::cout << std::setw(5) << static_cast<int>(alt_grid[i]);
        for (std::size_t j = 0; j < v_grid_kmh.size(); ++j) {
            if (m[i][j] < 1e8) {
                if (as_int) std::cout << std::setw(7) << static_cast<int>(m[i][j]);
                else std::cout << std::setw(7) << m[i][j];
            } else {
                std::cout << std::setw(7) << "---";
            }
        }
        std::cout << "\n";
    }
    std::cout << "\n";
}

//GNUPLOT

static void writeSinglePlotScript(const std::string& suffix, const std::string& title) {
    std::ofstream gp("plot_single.gp");
    gp << "# GNUPLOT: один график траектории\n";
    gp << "set terminal pngcairo size 800,600 enhanced\n";
    gp << "set output 'TU-154_single.png'\n\n";
    gp << "set title '" << title << "'\n";
    gp << "set xlabel 'Speed V (km/h)'\n";
    gp << "set ylabel 'Altitude H (m)'\n";
    gp << "set grid\n";
    gp << "set tics out\n";
    gp << "set border linewidth 1.2\n";
    gp << "set key left top\n";
    gp << "set key box\n";
    gp << "set key opaque\n";
    gp << "set datafile separator ','\n";
    gp << "plot 'trajectory_" << suffix << ".csv' every ::1 using 3:2 with lines \\\n";
    gp << "     lw 2 pt 7 ps 1 title 'Flight path'\n";
}

static void writeComparisonScripts(const TrajectoryResult& t, const TrajectoryResult& f) {
    {
        std::ofstream gp("plot_comparison.gp");
        gp << "# GNUPLOT: сравнение траекторий\n";
        gp << "set terminal pngcairo size 1200,800 enhanced font 'Verdana,12'\n";
        gp << "set output 'min_time_and_min_fuel.png'\n\n";
        gp << "set title 'TU-154 Trajectory Comparison'\n";
        gp << "set xlabel 'V (km/h)'\n";
        gp << "set ylabel 'H (m)'\n";
        gp << "set yrange [0:9000]\n";
        gp << "set grid\n";
        gp << "set tics out\n";
        gp << "set border linewidth 1.2\n";
        gp << "set key box\n";
        gp << "set key opaque\n";
        gp << "set key top left\n";
        gp << "set datafile separator ','\n\n";
        gp << "plot 'trajectory_min_time.csv' using 3:2 every ::1 \\\n";
        gp << "     with lines lw 2 lc rgb 'red' \\\n";
        gp << "     title 'Min Time Trajectory', \\\n";
        gp << "     'trajectory_min_fuel.csv' using 3:2 every ::1 \\\n";
        gp << "     with lines lw 2 lc rgb 'blue' \\\n";
        gp << "     title 'Min Fuel Trajectory";
    }

    // Минимум времени
    {
        std::ofstream gp("plot_min_time.gp");
        gp << "# GNUPLOT: траектория (минимум времени)\n";
        gp << "set terminal pngcairo size 800,600 enhanced\n";
        gp << "set output 'min_time.png'\n\n";
        gp << "set title 'TU-154 - Minimize Time'\n";
        gp << "set xlabel 'V (km/h)'\n";
        gp << "set ylabel 'H (m)'\n";
        gp << "set yrange [0:9000]\n";
        gp << "set grid\n";
        gp << "set tics out\n";
        gp << "set border linewidth 1.2\n";
        gp << "set key box\n";
        gp << "set key opaque\n";
        gp << "set datafile separator ','\n";
        gp << "plot 'trajectory_min_time.csv' using 3:2 every ::1 \\\n";
        gp << "     with lines lw 2 lc rgb 'red' \\\n";
        gp << "     title 'Min Time Trajectory'\n";
    }

    // Минимум топлива
    {
        std::ofstream gp("plot_min_fuel.gp");
        gp << "# GNUPLOT: траектория (минимум топлива)\n";
        gp << "set terminal pngcairo size 800,600 enhanced\n";
        gp << "set output 'min_fuel.png'\n\n";
        gp << "set title 'TU-154 - Minimize Fuel'\n";
        gp << "set xlabel 'V (km/h)'\n";
        gp << "set ylabel 'H (m)'\n";
        gp << "set yrange [0:9000]\n";
        gp << "set grid\n";
        gp << "set tics out\n";
        gp << "set border linewidth 1.2\n";
        gp << "set key box\n";
        gp << "set key opaque\n";
        gp << "set datafile separator ','\n";
        gp << "plot 'trajectory_min_fuel.csv' using 3:2 every ::1 \\\n";
        gp << "     with lines lw 2 lc rgb 'blue' \\\n";
        gp << "     title 'Min Fuel Trajectory'\n";
    }

    //для Windows
    {
        std::ofstream bat("run_plots.bat");
        bat << "@echo off\n";
        bat << "echo Running GNUPLOT scripts for TU-154...\n";
        bat << "echo.\n";
        bat << "gnuplot plot_comparison.gp\n";
        bat << "gnuplot plot_min_time.gp\n";
        bat << "gnuplot plot_min_fuel.gp\n";
        bat << "echo.\n";
        bat << "echo Plots created:\n";
        bat << "echo - min_time_and_min_fuel.png\n";
        bat << "echo - min_time.png\n";
        bat << "echo - min_fuel.png\n";
        bat << "echo.\n";
        bat << "pause\n";
    }

    // для mac
    {
        std::ofstream sh("run_plots.sh");
        sh << "#!/usr/bin/env bash\n";
        sh << "set -e\n";
        sh << "echo 'Running GNUPLOT scripts for TU-154...'\n";
        sh << "gnuplot plot_comparison.gp\n";
        sh << "gnuplot plot_min_time.gp\n";
        sh << "gnuplot plot_min_fuel.gp\n";
        sh << "echo 'Plots created:'\n";
        sh << "echo ' - min_time_and_min_fuel.png'\n";
        sh << "echo ' - min_time.png'\n";
        sh << "echo ' - min_fuel.png'\n";
    }
}


static TrajectoryResult solveTrajectory(Criterion criterion, const std::string& name) {
    TrajectoryResult traj;
    traj.name = name;

    std::cout << "\n========================================\n";
    if (criterion == Criterion::MinTime) {
        std::cout << "CRITERION: MINIMIZE TIME (" << name << ")\n";
    } else {
        std::cout << "CRITERION: MINIMIZE FUEL (" << name << ")\n";
    }
    std::cout << "========================================\n\n";

    const int N = cfg::kGridN;

    const double dH = (cfg::kAltFinishM - cfg::kAltStartM) / N;
    const double dV_kmh = (cfg::kVFinishKmh - cfg::kVStartKmh) / N;

    std::vector<double> alt_grid(N + 1);
    std::vector<double> v_grid_kmh(N + 1);
    std::vector<double> v_grid_ms(N + 1);

    for (int i = 0; i <= N; ++i) {
        alt_grid[i] = cfg::kAltStartM + i * dH;
        v_grid_kmh[i] = cfg::kVStartKmh + i * dV_kmh;
        v_grid_ms[i] = v_grid_kmh[i] / 3.6;
    }

    std::vector<double> power_candidates;
    double max_vy_factor = 1.0;

    if (criterion == Criterion::MinTime) {
        power_candidates = {1.08, 1.05, 1.00};
        max_vy_factor = 1.0;
    } else {
        power_candidates = {0.88, 0.82, 0.75};
        max_vy_factor = 0.65;
    }

    std::vector<std::vector<double>> best_cost(N + 1, std::vector<double>(N + 1, cfg::kInf));
    std::vector<std::vector<double>> best_time(N + 1, std::vector<double>(N + 1, 0.0));
    std::vector<std::vector<double>> best_fuel(N + 1, std::vector<double>(N + 1, 0.0));

    std::vector<std::vector<int>> prev_i(N + 1, std::vector<int>(N + 1, -1));
    std::vector<std::vector<int>> prev_j(N + 1, std::vector<int>(N + 1, -1));
    std::vector<std::vector<StepType>> step_type(N + 1, std::vector<StepType>(N + 1, StepType::Accel));

    best_cost[0][0] = 0.0;

    for (int i = 0; i <= N; ++i) {
        for (int j = 0; j <= N; ++j) {
            if (best_cost[i][j] >= cfg::kInf / 2) continue;

            const double alt1 = alt_grid[i];
            const double v1 = v_grid_ms[j];

            for (double power_setting : power_candidates) {

                if (j < N) {
                    const double v2 = v_grid_ms[j + 1];
                    const SegmentResult seg = computeAccelSegment(alt1, v1, v2, cfg::kMassKg, power_setting);
                    if (seg.valid) {
                        const double add = (criterion == Criterion::MinTime) ? seg.time_s : seg.fuel_kg;
                        const double new_cost = best_cost[i][j] + add;

                        if (new_cost < best_cost[i][j + 1]) {
                            best_cost[i][j + 1] = new_cost;
                            best_time[i][j + 1] = best_time[i][j] + seg.time_s;
                            best_fuel[i][j + 1] = best_fuel[i][j] + seg.fuel_kg;
                            prev_i[i][j + 1] = i;
                            prev_j[i][j + 1] = j;
                            step_type[i][j + 1] = StepType::Accel;
                        }
                    }
                }

                if (i < N) {
                    const double alt2 = alt_grid[i + 1];
                    const SegmentResult seg = computeClimbSegment(alt1, alt2, v1, cfg::kMassKg, power_setting, max_vy_factor);
                    if (seg.valid) {
                        const double add = (criterion == Criterion::MinTime) ? seg.time_s : seg.fuel_kg;
                        const double new_cost = best_cost[i][j] + add;

                        if (new_cost < best_cost[i + 1][j]) {
                            best_cost[i + 1][j] = new_cost;
                            best_time[i + 1][j] = best_time[i][j] + seg.time_s;
                            best_fuel[i + 1][j] = best_fuel[i][j] + seg.fuel_kg;
                            prev_i[i + 1][j] = i;
                            prev_j[i + 1][j] = j;
                            step_type[i + 1][j] = StepType::Climb;
                        }
                    }
                }

                if (i < N && j < N) {
                    const double alt2 = alt_grid[i + 1];
                    const double v2 = v_grid_ms[j + 1];
                    const SegmentResult seg = computeAccelClimbSegment(alt1, alt2, v1, v2, cfg::kMassKg, power_setting, max_vy_factor);
                    if (seg.valid) {
                        const double add = (criterion == Criterion::MinTime) ? seg.time_s : seg.fuel_kg;
                        const double new_cost = best_cost[i][j] + add;

                        if (new_cost < best_cost[i + 1][j + 1]) {
                            best_cost[i + 1][j + 1] = new_cost;
                            best_time[i + 1][j + 1] = best_time[i][j] + seg.time_s;
                            best_fuel[i + 1][j + 1] = best_fuel[i][j] + seg.fuel_kg;
                            prev_i[i + 1][j + 1] = i;
                            prev_j[i + 1][j + 1] = j;
                            step_type[i + 1][j + 1] = StepType::AccelClimb;
                        }
                    }
                }
            }
        }
    }

    const std::string suffix = (criterion == Criterion::MinTime) ? "min_time" : "min_fuel";

    // Сохранение матриц
    writeMatrixCsv("time_matrix_" + suffix + ".csv", alt_grid, v_grid_kmh, best_time);
    writeMatrixCsv("fuel_matrix_" + suffix + ".csv", alt_grid, v_grid_kmh, best_fuel);

    if (best_cost[N][N] >= cfg::kInf / 2) {
        std::cout << "ERROR: No path found!\n";
        return traj;
    }

    // Восстановление пути
    std::vector<std::pair<double, double>> path;
    std::vector<StepType> steps;
    std::vector<double> seg_times;
    std::vector<double> seg_fuels;

    int ci = N, cj = N;
    while (ci >= 0 && cj >= 0) {
        path.emplace_back(alt_grid[ci], v_grid_kmh[cj]);
        steps.push_back(step_type[ci][cj]);

        const int pi = prev_i[ci][cj];
        const int pj = prev_j[ci][cj];
        if (pi == -1) break;

        seg_times.push_back(best_time[ci][cj] - best_time[pi][pj]);
        seg_fuels.push_back(best_fuel[ci][cj] - best_fuel[pi][pj]);

        ci = pi;
        cj = pj;
    }

    std::reverse(path.begin(), path.end());
    std::reverse(steps.begin(), steps.end());
    std::reverse(seg_times.begin(), seg_times.end());
    std::reverse(seg_fuels.begin(), seg_fuels.end());

    writeTrajectoryCsv("trajectory_" + suffix + ".csv", path, steps, seg_times, seg_fuels);

    int used_accel = 0, used_climb = 0, used_accel_climb = 0;
    for (std::size_t k = 1; k < steps.size(); ++k) {
        if (steps[k] == StepType::Accel) ++used_accel;
        else if (steps[k] == StepType::Climb) ++used_climb;
        else ++used_accel_climb;
    }

    printMatrix("Time matrix (s):", alt_grid, v_grid_kmh, best_time, true);
    printMatrix("Fuel matrix (kg):", alt_grid, v_grid_kmh, best_fuel, true);

    std::cout << "Optimal trajectory:\n";
    std::cout << "--------------------------------------------------------------------------\n";
    std::cout << "Pt\tH (m)\t\tV (km/h)\tManeuver\t\tTime (s)\tFuel (kg)\n";
    std::cout << "--------------------------------------------------------------------------\n";

    for (std::size_t k = 0; k < path.size(); ++k) {
        std::cout << (k + 1) << "\t"
                  << std::fixed << std::setprecision(1)
                  << std::setw(8) << path[k].first << "\t"
                  << std::setw(8) << path[k].second << "\t";

        if (k == 0) {
            std::cout << "Start\t\t\t0\t\t0\n";
            continue;
        }

        if (steps[k] == StepType::Accel) std::cout << "Accel\t\t\t";
        else if (steps[k] == StepType::Climb) std::cout << "Climb\t\t\t";
        else std::cout << "Accel+Climb\t\t";

        std::cout << std::setw(8) << seg_times[k - 1] << "\t"
                  << std::setw(8) << seg_fuels[k - 1] << "\n";
    }

    const double total_time = best_time[N][N];
    const double total_fuel = best_fuel[N][N];

    const double delta_h = cfg::kAltFinishM - cfg::kAltStartM;
    const double avg_vy = delta_h / total_time;

    std::cout << "\n=============================================\n";
    std::cout << "Trajectory maneuver usage:\n";
    std::cout << "- Accel:       " << used_accel << " time(s)\n";
    std::cout << "- Climb:       " << used_climb << " time(s)\n";
    std::cout << "- Accel+Climb: " << used_accel_climb << " time(s)\n";
    std::cout << "---------------------------------------------\n";

    std::cout << std::fixed << std::setprecision(2);
    std::cout << "Total time:    " << total_time << " s  (" << total_time / 60.0 << " min)\n";
    std::cout << "Total fuel:    " << total_fuel << " kg\n";
    std::cout << "Average Vy:    " << avg_vy << " m/s  (" << avg_vy * 60.0 << " m/min)\n";

    std::cout << "\nFiles created:\n";
    std::cout << "- trajectory_" << suffix << ".csv\n";
    std::cout << "- time_matrix_" << suffix << ".csv\n";
    std::cout << "- fuel_matrix_" << suffix << ".csv\n";
    std::cout << "=============================================\n";

    traj.path = std::move(path);
    traj.steps = std::move(steps);
    traj.segment_times_s = std::move(seg_times);
    traj.segment_fuels_kg = std::move(seg_fuels);
    traj.total_time_s = total_time;
    traj.total_fuel_kg = total_fuel;
    traj.avg_vy_ms = avg_vy;
    traj.used_accel = used_accel;
    traj.used_climb = used_climb;
    traj.used_accel_climb = used_accel_climb;

    return traj;
}


int main() {
    std::cout << std::fixed << std::setprecision(2);

    std::cout << "\n=================================================\n";
    std::cout << "   TU-154 TRAJECTORY OPTIMIZATION\n";
    std::cout << "=================================================\n";
    std::cout << "Aircraft:  TU-154 (mass " << cfg::kMassKg / 1000.0 << " t)\n";
    std::cout << "Engines:   " << cfg::kEngineCount << " x (nominal model), Max P = " << cfg::kThrustPercent << "%\n";
    std::cout << "Start:     H = " << cfg::kAltStartM << " m, V = " << cfg::kVStartKmh << " km/h\n";
    std::cout << "Finish:    H = " << cfg::kAltFinishM << " m, V = " << cfg::kVFinishKmh << " km/h\n";
    std::cout << "=================================================\n\n";

    int choice = 0;
    std::cout << "Choose optimization criterion:\n";
    std::cout << "1 - Minimize time\n";
    std::cout << "2 - Minimize fuel\n";
    std::cout << "3 - Compare both + GNUPLOT plots\n";
    std::cout << "Your choice (1, 2 or 3): ";
    std::cin >> choice;

    if (choice == 1) {
        (void)solveTrajectory(Criterion::MinTime, "min_time");
        writeSinglePlotScript("min_time", "TU-154 - Minimize Time");

        std::cout << "\n========================================\n";
        std::cout << "To generate plot, run:\n";
        std::cout << "gnuplot plot_single.gp\n";
        std::cout << "Output: TU-154_single.png\n";
        std::cout << "========================================\n";

    } else if (choice == 2) {
        (void)solveTrajectory(Criterion::MinFuel, "min_fuel");
        writeSinglePlotScript("min_fuel", "TU-154 - Minimize Fuel");

        std::cout << "\n========================================\n";
        std::cout << "To generate plot, run:\n";
        std::cout << "gnuplot plot_single.gp\n";
        std::cout << "Output: TU-154_single.png\n";
        std::cout << "========================================\n";

    } else if (choice == 3) {
        const TrajectoryResult t = solveTrajectory(Criterion::MinTime, "min_time");
        const TrajectoryResult f = solveTrajectory(Criterion::MinFuel, "min_fuel");

        writeComparisonScripts(t, f);

        std::cout << "\n========================================\n";
        std::cout << "Attempting to run GNUPLOT scripts...\n";

#ifdef _WIN32
        if (std::system("gnuplot --version > nul 2>&1") == 0) {
            std::cout << "GNUPLOT found. Running scripts...\n\n";
            std::system("run_plots.bat");
        } else {
            std::cout << "GNUPLOT not found in PATH.\n";
            std::cout << "Please install GNUPLOT and run scripts manually:\n";
            std::cout << "gnuplot plot_comparison.gp\n";
            std::cout << "gnuplot plot_min_time.gp\n";
            std::cout << "gnuplot plot_min_fuel.gp\n";
        }
#else
        if (std::system("which gnuplot > /dev/null 2>&1") == 0) {
            std::cout << "GNUPLOT found. Running scripts...\n";
            std::system("bash run_plots.sh");
        } else {
            std::cout << "GNUPLOT not found.\n";
            std::cout << "Install it (examples):\n";
            std::cout << "- Ubuntu: sudo apt-get install gnuplot\n";
            std::cout << "- macOS:  brew install gnuplot\n";
        }
#endif

        std::cout << "========================================\n";

    } else {
        std::cout << "\nInvalid choice!\n";
    }

    std::cout << "\nProgram completed.\n";
    return 0;
}
