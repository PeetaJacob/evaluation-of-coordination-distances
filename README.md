# ITU-R P.620 协调距离预测软件

## 项目概述

本工程实现了基于 `ITU-R P.620-7` 的协调距离预测软件，面向 `100 MHz ~ 105 GHz` 频段地球站周围协调区预测的工程应用。

当前代码库已实现以下能力：

- `propagation mode (1)`：
  - `100 MHz ~ 790 MHz`
  - `790 MHz ~ 60 GHz`
  - `60 GHz ~ 105 GHz`
- `propagation mode (2)` hydrometeor scatter
- GIS 路径分析：
  - 大圆路径采样
  - 海陆分类
  - `d_c`
  - `d_lm`
  - `d_tm`
  - terrain shielding
- `0°~359°` 全方位协调区轮廓生成
- 可直接导入 QGIS 的 GeoJSON 导出
- 面向未来 `P.836 / P.837 / P.838 / P.839` gridded data 的统一接口

本仓库当前以 **C++20 库 + 单元测试 + 工程文档** 的形式组织。

## 已实现建议书范围

### ITU-R P.620-7

- Attachment 2 Section 2
  - `100 MHz ~ 790 MHz`
  - 公式 `(14)~(18)`
- Attachment 2 Section 3
  - `790 MHz ~ 60 GHz`
  - 公式 `(20)~(41)`
- Attachment 2 Section 4
  - `60 GHz ~ 105 GHz`
  - 公式 `(43)~(49)`
- Attachment 3
  - hydrometeor scatter mode (2)
  - 公式 `(50)~(77)`
  - 辅助轮廓几何公式 `(78)~(82)`

### 未来数据接口预留

- `ITU-R P.836`
- `ITU-R P.837`
- `ITU-R P.838`
- `ITU-R P.839`

## 功能特性

- 强类型物理量建模
- 模块化传播模型实现
- 确定性迭代求解器
- 显式区分：
  - `L3`
  - `L4`
  - `L5`
  - `L6`
- 显式 `dB` 运算与 `log10` 运算
- 基于 WGS84 的大圆路径分析
- 支持跨反经线连续处理的协调区 polygon 构建
- GeoJSON 导出
- 基于 GoogleTest 的回归测试

## 依赖说明

### 构建依赖

- CMake `>= 3.20`
- 支持 C++20 的编译器
  - GCC / MinGW
  - Clang
  - MSVC

### 测试依赖

当前 `CMakeLists.txt` 使用本地 GoogleTest 源码目录，通过以下变量指定：

```cmake
P620_GTEST_ROOT
```

当前 Windows 开发环境中的配置为：

```text
C:/Program Files/MATLAB/R2025b/sys/ros2/win64/ros2/src/gtest_vendor
```

如果在其他机器构建，请提供有效的 GoogleTest 源码路径。

### 运行期依赖

- 当前核心传播模型、GIS 抽象、轮廓生成和 GeoJSON 导出 **不依赖外部运行库**
- 当前代码 **尚未要求 GDAL**
- 当前代码 **尚未要求 NetCDF/HDF5**

## 工程目录结构

```text
.
├── CMakeLists.txt
├── README.md
├── AGENTS.md
├── docs/
│   ├── p620_software_design_specification.md
│   ├── p620_input_output_interface_specification.md
│   ├── p620_test_report.md
│   ├── p620_core_formulas.md
│   └── R-REC-P.620-7-201706-I!!PDF-C.pdf
├── src/
│   ├── p620_common_types.h
│   ├── p620_propagation_mode_1_low_band.h
│   ├── p620_propagation_mode_1_low_band.cpp
│   ├── p620_propagation_mode_1.h
│   ├── p620_propagation_mode_1.cpp
│   ├── p620_propagation_mode_1_60_to_105.h
│   ├── p620_propagation_mode_1_60_to_105.cpp
│   ├── p620_rain_scatter_mode_2.h
│   ├── p620_rain_scatter_mode_2.cpp
│   ├── p620_gis_path_analysis.h
│   ├── p620_gis_path_analysis.cpp
│   ├── p620_coordination_contour.h
│   ├── p620_coordination_contour.cpp
│   ├── p620_itu_recommendation_data.h
│   └── p620_itu_recommendation_data.cpp
└── tests/
    ├── p620_propagation_mode_1_low_band_tests.cpp
    ├── p620_propagation_mode_1_tests.cpp
    ├── p620_propagation_mode_1_60_to_105_tests.cpp
    ├── p620_rain_scatter_mode_2_tests.cpp
    ├── p620_gis_path_analysis_tests.cpp
    ├── p620_coordination_contour_tests.cpp
    └── p620_itu_recommendation_data_tests.cpp
```

## 编译方法

### Windows

以 MinGW Makefiles 为例：

```powershell
cmake -S . -B build_mingw `
  -G "MinGW Makefiles" `
  -DCMAKE_CXX_COMPILER="D:/Program Files (x86)/Compiler/mingw64/bin/g++.exe" `
  -DP620_GTEST_ROOT="C:/Program Files/MATLAB/R2025b/sys/ros2/win64/ros2/src/gtest_vendor"

cmake --build build_mingw
```

如果使用其他编译器，请相应调整：

- `CMAKE_CXX_COMPILER`
- `P620_GTEST_ROOT`

### Linux

以 GNU Makefiles 为例：

```bash
cmake -S . -B build \
  -G "Unix Makefiles" \
  -DCMAKE_CXX_COMPILER=g++ \
  -DP620_GTEST_ROOT=/path/to/googletest

cmake --build build -j
```

说明：

- `P620_GTEST_ROOT` 目录中应至少包含：
  - `src/gtest-all.cc`
  - `src/gtest_main.cc`
  - `include/gtest/gtest.h`
- 当前工程不会自动下载 GoogleTest。

## 运行方法

### 运行全部测试

#### Windows

```powershell
ctest --test-dir build_mingw --output-on-failure
```

#### Linux

```bash
ctest --test-dir build --output-on-failure
```

### 运行单个测试程序

#### Windows

```powershell
.\build_mingw\p620_mode1_low_band_tests.exe
.\build_mingw\p620_mode1_tests.exe
.\build_mingw\p620_mode1_60_to_105_tests.exe
.\build_mingw\p620_mode2_tests.exe
.\build_mingw\p620_gis_tests.exe
.\build_mingw\p620_coordination_contour_tests.exe
.\build_mingw\p620_itu_recommendation_data_tests.exe
```

#### Linux

```bash
./build/p620_mode1_low_band_tests
./build/p620_mode1_tests
./build/p620_mode1_60_to_105_tests
./build/p620_mode2_tests
./build/p620_gis_tests
./build/p620_coordination_contour_tests
./build/p620_itu_recommendation_data_tests
```

## 当前使用方式

当前仓库提供的是：

- 可复用的 C++ 库
- GoogleTest 测试程序
- 工程文档

当前仓库 **尚未提供统一的最终用户命令行程序**，例如：

- `p620_cli`
- `p620_contour_export`

因此，如果需要将算法接入业务系统，应直接在应用代码中包含 `src/` 目录下的头文件并实例化对应类。

## 输入参数概览

完整接口文档见：

- [docs/p620_input_output_interface_specification.md](docs/p620_input_output_interface_specification.md)

以下仅给出工程使用层面的摘要。

### 通用单位

| 量纲 | 单位 |
| --- | --- |
| 频率 | `GHz` |
| 距离 | `km` |
| 高度 | `km` |
| 损耗 | `dB` |
| 比衰减 | `dB/km` |
| 角度 | `degree` |
| 时间百分比 | `%` |
| 雨率 | `mm/h` |

### 各模块主要输入

#### 低频段 mode (1)

`PropagationMode1LowBandInput`

- `f`
- `p1`
- `dmin`
- `dmax1`
- `s`
- `Lb_p1`
- `A_h`
- `profile`

#### 中频段 mode (1)

`PropagationMode1Input`

- `f`
- `p1`
- `dmin`
- `dmax1`
- `Lb_p1`
- `A_h`
- `theta_h`
- `N0`
- `beta_p`
- `zeta_r`
- `d_c`
- `rho_0`
- `rho_dmin`
- `profile`

#### `60 GHz ~ 105 GHz` mode (1)

`PropagationMode1_60To105Input`

- `f`
- `p`
- `dmin`
- `dmax1`
- `s`
- `A_h`
- `Lb_p`
- `Lbq_p`
- `contour_type`
- `d1`

#### rain scatter mode (2)

`RainScatterMode2Input`

- `f`
- `p2`
- `dmin`
- `s`
- `dmax2`
- `R_p2`
- `gamma_R`
- `h_R`
- `rho`
- `epsilon`
- `epsilon_s`
- `G_T`
- `Lb_p2`
- `r_E`
- `antenna_pattern`

#### GIS 路径分析

`GreatCirclePathRequest`

- 地球站纬度 / 经度
- 方位角
- 路径长度

`GisPathAnalysisOptions`

- 采样步长
- 海岸缓冲距离
- 地球站离地高度
- 有效地球半径

## 输出结果概览

### 主要输出

#### 低频段 mode (1)

`PropagationMode1LowBandOutput`

- `L1`
- `d1`
- `reached_dmax1`
- `final_iteration_index`
- 迭代记录

#### 中频段 mode (1)

`PropagationMode1Output`

- `d1`
- `L3`
- `L4`
- `L5`
- `L6`
- `reached_dmax1`
- `final_iteration_index`
- 迭代记录

#### `60 GHz ~ 105 GHz` mode (1)

`PropagationMode1_60To105Output`

- `d1`
- `dq`
- `di_final`
- `L9`
- `reached_distance_limit`
- `final_iteration_index`
- 迭代记录

#### rain scatter mode (2)

`RainScatterMode2MainContourResult`

- `d_r`
- `d_e`
- `L_r`
- `terminated_by_L_r`
- `terminated_by_dmin`

#### GIS 输出

`GisPathAnalysisResult`

- `d_c`
- `d_lm`
- `d_tm`
- `terrain_shielding`

#### 协调区轮廓输出

`CoordinationContourResult`

- `0°~359°` 每个方向一个样点
- `d_mode_1`
- `d_mode_2`
- `d_coordination = max(d_mode_1, d_mode_2)`
- 协调区 polygon

## 下游工程 CMake 接入示例

下游工程可参考如下 `CMakeLists.txt` 片段：

```cmake
add_executable(my_p620_app main.cpp)

target_include_directories(my_p620_app PRIVATE ${CMAKE_SOURCE_DIR}/src)

target_link_libraries(
    my_p620_app
    PRIVATE
    p620_mode1
    p620_mode1_low_band
    p620_mode1_60_to_105
    p620_mode2
    p620_gis
    p620_coordination_contour
    p620_itu_recommendation_data
)
```

## 示例用法

### 示例 1：中频段 mode (1)

```cpp
auto profile = std::make_shared<p620::VectorPropagationMode1Profile>(
    std::vector<p620::PropagationMode1Point>{
        {p620::DistanceKm{10.0}, p620::WaterVapourDensityGm3{6.0}, p620::DistanceKm{4.0}, p620::DistanceKm{2.0}},
        {p620::DistanceKm{11.0}, p620::WaterVapourDensityGm3{6.1}, p620::DistanceKm{4.1}, p620::DistanceKm{2.0}}
    });

p620::PropagationMode1Input input{
    .f = p620::FrequencyGHz{6.0},
    .p1 = p620::TimePercentage{0.1},
    .dmin = p620::DistanceKm{10.0},
    .dmax1 = p620::DistanceKm{40.0},
    .Lb_p1 = p620::LossDb{180.0},
    .A_h = p620::LossDb{5.0},
    .theta_h = p620::AngleDeg{1.0},
    .N0 = p620::Refractivity{320.0},
    .beta_p = p620::Dimensionless{0.5},
    .zeta_r = p620::AngleDeg{45.0},
    .d_c = p620::DistanceKm{5.0},
    .rho_0 = p620::WaterVapourDensityGm3{7.0},
    .rho_dmin = p620::WaterVapourDensityGm3{6.0},
    .profile = profile,
};

p620::PropagationMode1IterativeSolver solver;
const p620::PropagationMode1Output output = solver.solve(input);
```

### 示例 2：协调区轮廓生成

```cpp
auto elevation_provider = std::make_shared<p620::FunctionElevationProvider>(
    [](const p620::GeoCoordinateDeg&) { return p620::HeightKm{0.0}; });

auto surface_classifier = std::make_shared<p620::FunctionSurfaceClassifier>(
    [](const p620::GeoCoordinateDeg&) { return p620::SurfaceClass::Land; });

auto gis_analyzer = std::make_shared<p620::GisPathAnalyzer>(
    elevation_provider,
    surface_classifier);

auto mode_1_evaluator = std::make_shared<p620::FunctionCoordinationDistanceEvaluator>(
    [](const p620::CoordinationDistanceContext&) { return p620::DistanceKm{80.0}; });

auto mode_2_evaluator = std::make_shared<p620::FunctionCoordinationDistanceEvaluator>(
    [](const p620::CoordinationDistanceContext&) { return p620::DistanceKm{60.0}; });

p620::CoordinationContourGenerator generator(
    gis_analyzer,
    mode_1_evaluator,
    mode_2_evaluator);

const p620::CoordinationContourResult contour = generator.generate(
    p620::CoordinationContourRequest{
        .earth_station = p620::GeoCoordinateDeg{
            .latitude = p620::LatitudeDeg{35.0},
            .longitude = p620::LongitudeDeg{120.0},
        },
        .analysis_distance = p620::DistanceKm{200.0},
        .gis_options = p620::GisPathAnalysisOptions{
            .sample_step = p620::DistanceKm{1.0},
            .coastal_buffer_km = p620::DistanceKm{10.0},
            .station_height_agl = p620::HeightKm{0.03},
            .effective_earth_radius_km = p620::DistanceKm{8500.0},
        },
    });
```

## 示例命令

### 配置

#### Windows

```powershell
cmake -S . -B build_mingw -G "MinGW Makefiles" `
  -DCMAKE_CXX_COMPILER="D:/Program Files (x86)/Compiler/mingw64/bin/g++.exe" `
  -DP620_GTEST_ROOT="C:/Program Files/MATLAB/R2025b/sys/ros2/win64/ros2/src/gtest_vendor"
```

#### Linux

```bash
cmake -S . -B build \
  -G "Unix Makefiles" \
  -DCMAKE_CXX_COMPILER=g++ \
  -DP620_GTEST_ROOT=/path/to/googletest
```

### 编译

#### Windows

```powershell
cmake --build build_mingw
```

#### Linux

```bash
cmake --build build -j
```

### 测试

#### Windows

```powershell
ctest --test-dir build_mingw --output-on-failure
```

#### Linux

```bash
ctest --test-dir build --output-on-failure
```

## GeoJSON 示例

协调区导出结果为 WGS84 `FeatureCollection`：

```json
{
  "type": "FeatureCollection",
  "features": [
    {
      "type": "Feature",
      "properties": {
        "crs": "WGS84",
        "earth_station_longitude": 120.000000000000,
        "earth_station_latitude": 35.000000000000,
        "analysis_distance_km": 200.000000000000,
        "crosses_antimeridian": false
      },
      "geometry": {
        "type": "Polygon",
        "coordinates": [
          [
            [120.920000000000, 35.001000000000],
            [120.918000000000, 35.015000000000],
            [120.910000000000, 35.030000000000],
            [120.920000000000, 35.001000000000]
          ]
        ]
      }
    }
  ]
}
```

## 工程文档

当前已整理的工程文档包括：

- [软件设计说明书](docs/p620_software_design_specification.md)
- [输入输出接口说明书](docs/p620_input_output_interface_specification.md)
- [测试报告](docs/p620_test_report.md)
- [核心公式整理](docs/p620_core_formulas.md)

## 当前实现状态

当前状态如下：

- 核心传播库：已实现
- 单元测试：已实现
- GIS 抽象：已实现
- 协调区轮廓：已实现
- GeoJSON 导出：已实现
- 外部数据统一接口：已实现
- 统一生产级 CLI：未实现
- GDAL 接入：未实现
- NetCDF/HDF5 后端：未实现

## 备注

- 当前工程适合作为：
  - ITU-R P.620 工程实现基线
  - 科研/验收测试基础库
  - 后续生产系统集成的算法内核
- 后续扩展中如果标准公式存在不明确之处，工程规则是：
  - 明确标注 `TODO`
  - 不允许自行猜测公式含义
