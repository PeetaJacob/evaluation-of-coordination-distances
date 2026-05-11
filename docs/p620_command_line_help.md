# ITU-R P.620 协调区预测软件命令行帮助文档

## 1. 文档目的

本文档给出当前 ITU-R P.620 协调区预测软件的命令行帮助信息规范，采用 Linux 风格组织，覆盖：

- 参数说明
- 示例命令
- 输入文件格式
- 输出文件格式
- 错误提示

本文档同时说明当前仓库中的实际可执行状态，避免命令行帮助文档与现有实现不一致。

## 2. 当前实现状态

当前仓库已经提供可编译示例程序：

- `p620_api_usage_example`

该程序用于展示 API 初始化、GIS 路径分析、mode (1) / mode (2) 计算、协调区轮廓生成和 GeoJSON 导出，但它不是统一的生产级命令行工具，因此：

- 当前仓库中“已实现并可运行”的命令行为示例程序执行方式
- 本文档中 `p620_cli` 的帮助内容定义为统一命令行接口规范
- `p620_cli` 适合作为后续正式 CLI 落地时的帮助文本基线

## 3. 当前可执行示例程序

### 3.1 名称

`p620_api_usage_example`

### 3.2 用法

```bash
./p620_api_usage_example
```

### 3.3 行为

程序执行固定演示流程，不接收命令行参数，输出内容包括：

- GIS 路径分析结果
- 单方位 mode (1) 协调距离
- 单方位 mode (2) 协调距离
- 0°~359° 协调区轮廓统计
- GeoJSON 文件导出路径

### 3.4 输出文件

默认输出：

```text
p620_coordination_contour_example.geojson
```

输出位置为当前工作目录。

### 3.5 示例命令

```bash
cmake --build build_mingw --target p620_api_usage_example
./build_mingw/p620_api_usage_example.exe
```

Linux 环境中对应为：

```bash
cmake --build build --target p620_api_usage_example
./build/p620_api_usage_example
```

## 4. 统一命令行接口规范

以下内容定义建议的正式命令行工具接口：

```text
p620_cli
```

### 4.1 帮助文本

```text
NAME
    p620_cli - ITU-R P.620 coordination area prediction tool

SYNOPSIS
    p620_cli contour --input <file> --output <file> [options]
    p620_cli single-path --input <file> [options]
    p620_cli gis-profile --input <file> [options]
    p620_cli --help
    p620_cli <subcommand> --help

DESCRIPTION
    Compute ITU-R P.620 coordination distance and coordination contour
    for earth stations in the frequency range 100 MHz to 105 GHz.

SUBCOMMANDS
    contour
        Compute 0° to 359° coordination contour and export GeoJSON.

    single-path
        Compute GIS path metrics and propagation results for one azimuth.

    gis-profile
        Sample the great-circle path and export terrain / land-sea profile.

GLOBAL OPTIONS
    --input <file>
        Input JSON file.

    --output <file>
        Output file path. Required by contour. Optional for other subcommands.

    --format <json|geojson>
        Output serialization format. Default depends on subcommand.

    --log-level <trace|debug|info|warn|error>
        Logging verbosity. Default: info.

    --threads <n>
        Number of worker threads for contour generation. n >= 1.

    --help
        Show help message.

    --version
        Show version information.
```

## 5. 子命令参数说明

### 5.1 `contour`

用途：

- 对 `0°~359°` 每个方位计算协调距离
- 取 `mode (1)` 与 `mode (2)` 的最大值
- 生成 WGS84 协调区 polygon
- 导出 GeoJSON

建议用法：

```bash
p620_cli contour --input case_contour.json --output contour.geojson
```

参数说明：

| 参数 | 类型 | 是否必选 | 说明 |
| --- | --- | --- | --- |
| `--input <file>` | path | 是 | 输入 JSON 文件 |
| `--output <file>` | path | 是 | 输出 GeoJSON 文件 |
| `--analysis-distance-km <value>` | double | 否 | 最大分析距离，单位 `km`；未指定时从输入文件读取 |
| `--sample-step-km <value>` | double | 否 | GIS 采样步长，单位 `km` |
| `--threads <n>` | integer | 否 | 并行计算线程数 |
| `--log-level <level>` | string | 否 | 日志级别 |

### 5.2 `single-path`

用途：

- 计算单一方位的大圆路径
- 输出 `d_c`
- 输出 `d_lm`
- 输出 `d_tm`
- 输出 terrain shielding
- 输出 mode (1) 与 mode (2) 结果

建议用法：

```bash
p620_cli single-path --input case_single_path.json --format json
```

参数说明：

| 参数 | 类型 | 是否必选 | 说明 |
| --- | --- | --- | --- |
| `--input <file>` | path | 是 | 输入 JSON 文件 |
| `--output <file>` | path | 否 | 输出 JSON 文件；未指定时打印到标准输出 |
| `--format json` | enum | 否 | 输出格式，默认 `json` |
| `--log-level <level>` | string | 否 | 日志级别 |

### 5.3 `gis-profile`

用途：

- 对指定方位和距离进行大圆路径采样
- 导出海陆分类和地形剖面
- 为传播模型输入准备 `d_c / d_lm / d_tm / terrain shielding`

建议用法：

```bash
p620_cli gis-profile --input case_gis.json --output profile.json
```

参数说明：

| 参数 | 类型 | 是否必选 | 说明 |
| --- | --- | --- | --- |
| `--input <file>` | path | 是 | 输入 JSON 文件 |
| `--output <file>` | path | 否 | 输出 JSON 文件 |
| `--format json` | enum | 否 | 输出格式，默认 `json` |

## 6. 输入文件格式

### 6.1 总体要求

输入文件采用 UTF-8 编码 JSON，建议扩展名：

```text
.json
```

所有单位必须显式统一：

- 频率：`GHz`
- 距离：`km`
- 高度：`km`
- 损耗：`dB`
- 比衰减：`dB/km`
- 角度：`degree`
- 时间百分比：`%`
- 雨率：`mm/h`

### 6.2 `contour` / `single-path` 输入结构

```json
{
  "earth_station": {
    "latitude_deg": 31.2,
    "longitude_deg": 120.0
  },
  "path": {
    "azimuth_deg": 90.0,
    "analysis_distance_km": 200.0
  },
  "mode_1": {
    "frequency_ghz": 6.0,
    "time_percentage_p1": 0.1,
    "required_loss_db": 165.0,
    "horizon_angle_deg": 0.2,
    "surface_refractivity_N0": 320.0,
    "beta_p": 0.5,
    "water_vapour_density_rho_0_gm3": 7.0,
    "water_vapour_density_rho_dmin_gm3": 6.0
  },
  "mode_2": {
    "frequency_ghz": 10.0,
    "time_percentage_p2": 0.01,
    "required_loss_db": 185.0,
    "rain_rate_R_p2_mmph": 8.0,
    "specific_attenuation_gamma_R_dbpkm": 0.6,
    "rain_height_h_R_km": 4.5,
    "water_vapour_density_rho_gm3": 7.5,
    "elevation_angle_deg": 8.0,
    "station_elevation_angle_deg": 8.0,
    "antenna_gain_db": 42.0,
    "effective_earth_radius_km": 8500.0
  },
  "gis": {
    "sample_step_km": 1.0,
    "coastal_buffer_km": 15.0,
    "station_height_agl_km": 0.03,
    "effective_earth_radius_km": 8500.0
  },
  "output": {
    "geojson_pretty": true
  }
}
```

### 6.3 字段说明

| JSON 路径 | 类型 | 单位 | 是否必选 | 说明 |
| --- | --- | --- | --- | --- |
| `earth_station.latitude_deg` | double | degree | 是 | 地球站纬度 |
| `earth_station.longitude_deg` | double | degree | 是 | 地球站经度 |
| `path.azimuth_deg` | double | degree | `single-path`/`gis-profile` 必选 | 分析方位角 |
| `path.analysis_distance_km` | double | km | 是 | 最大分析距离 |
| `mode_1.frequency_ghz` | double | GHz | 条件必选 | mode (1) 频率 |
| `mode_1.time_percentage_p1` | double | % | 条件必选 | mode (1) 时间百分比 |
| `mode_1.required_loss_db` | double | dB | 条件必选 | `Lb(p1)` 或对应要求损耗 |
| `mode_1.horizon_angle_deg` | double | degree | 条件必选 | horizon angle |
| `mode_1.surface_refractivity_N0` | double | 1 | 条件必选 | `N0` |
| `mode_1.beta_p` | double | 1 | 条件必选 | `beta_p` |
| `mode_1.water_vapour_density_rho_0_gm3` | double | g/m^3 | 条件必选 | `rho_0` |
| `mode_1.water_vapour_density_rho_dmin_gm3` | double | g/m^3 | 条件必选 | `rho(dmin)` |
| `mode_2.frequency_ghz` | double | GHz | 条件必选 | mode (2) 频率 |
| `mode_2.time_percentage_p2` | double | % | 条件必选 | mode (2) 时间百分比 |
| `mode_2.required_loss_db` | double | dB | 条件必选 | `Lb(p2)` |
| `mode_2.rain_rate_R_p2_mmph` | double | mm/h | 条件必选 | `R_p2` |
| `mode_2.specific_attenuation_gamma_R_dbpkm` | double | dB/km | 条件必选 | `gamma_R` |
| `mode_2.rain_height_h_R_km` | double | km | 条件必选 | `h_R` |
| `mode_2.water_vapour_density_rho_gm3` | double | g/m^3 | 条件必选 | `rho` |
| `mode_2.elevation_angle_deg` | double | degree | 条件必选 | `epsilon` |
| `mode_2.station_elevation_angle_deg` | double | degree | 条件必选 | `epsilon_s` |
| `mode_2.antenna_gain_db` | double | dB | 条件必选 | `G_T` |
| `mode_2.effective_earth_radius_km` | double | km | 条件必选 | `r_E` |
| `gis.sample_step_km` | double | km | 否 | GIS 采样步长 |
| `gis.coastal_buffer_km` | double | km | 否 | 海岸缓冲距离 |
| `gis.station_height_agl_km` | double | km | 否 | 站点离地高度 |
| `gis.effective_earth_radius_km` | double | km | 否 | 有效地球半径 |

## 7. 输出文件格式

### 7.1 `contour` 输出

输出格式为 GeoJSON `FeatureCollection`，WGS84 坐标系。

示例：

```json
{
  "type": "FeatureCollection",
  "features": [
    {
      "type": "Feature",
      "properties": {
        "crs": "WGS84",
        "earth_station_longitude": 120.0,
        "earth_station_latitude": 31.2,
        "analysis_distance_km": 200.0,
        "crosses_antimeridian": false
      },
      "geometry": {
        "type": "Polygon",
        "coordinates": [
          [
            [122.10, 31.20],
            [122.09, 31.25],
            [122.05, 31.30],
            [122.10, 31.20]
          ]
        ]
      }
    }
  ]
}
```

输出语义：

- `geometry.coordinates` 为协调区 polygon
- 每个顶点对应一个方位方向上的边界点
- `crosses_antimeridian` 表示 polygon 是否跨越反经线

### 7.2 `single-path` 输出

输出建议采用 JSON。

示例：

```json
{
  "path_analysis": {
    "d_c_km": 5.0,
    "d_lm_km": 150.0,
    "d_tm_km": 170.0,
    "terrain_shielding": {
      "terrain_shielded": false,
      "maximum_elevation_angle_deg": 0.019,
      "horizon_distance_km": 40.0,
      "horizon_terrain_height_amsl_km": 0.08
    }
  },
  "mode_1": {
    "coordination_distance_km": 120.0
  },
  "mode_2": {
    "coordination_distance_km": 200.0
  },
  "combined": {
    "coordination_distance_km": 200.0
  }
}
```

### 7.3 `gis-profile` 输出

输出建议采用 JSON，包含：

- 路径采样点坐标
- 地形高度
- 海陆分类
- `d_c`
- `d_lm`
- `d_tm`
- terrain shielding

## 8. 参数范围约束

下表给出 CLI 层应执行的基本输入检查：

| 参数 | 合法范围 |
| --- | --- |
| 频率 | `0.1 GHz ~ 105 GHz` |
| `p1` | 依据对应模型实现范围检查 |
| `p2` | 依据对应模型实现范围检查 |
| 纬度 | `-90 degree ~ 90 degree` |
| 经度 | `-180 degree ~ 180 degree` |
| 方位角 | `0 degree ~ 359 degree` |
| 距离 | `> 0 km` |
| 采样步长 | `> 0 km` |
| 雨率 | `>= 0 mm/h` |
| 有效地球半径 | `> 0 km` |

说明：

- `0.1 GHz` 对应 `100 MHz`
- 具体传播模型还应继续执行各自频段输入校验

## 9. 示例命令

### 9.1 生成协调区轮廓

```bash
p620_cli contour \
  --input examples/case_contour.json \
  --output output/coordination_contour.geojson
```

### 9.2 计算单方位路径

```bash
p620_cli single-path \
  --input examples/case_single_path.json \
  --output output/single_path_result.json
```

### 9.3 导出 GIS 剖面

```bash
p620_cli gis-profile \
  --input examples/case_gis_profile.json \
  --output output/gis_profile.json
```

### 9.4 查看帮助

```bash
p620_cli --help
p620_cli contour --help
p620_cli single-path --help
p620_cli gis-profile --help
```

## 10. 错误提示规范

命令行工具建议采用非零退出码，并输出清晰错误信息。

### 10.1 错误输出格式

```text
ERROR: <message>
```

### 10.2 典型错误

非法频率：

```text
ERROR: invalid frequency: 120.0 GHz is outside the supported range 0.1 GHz to 105 GHz
```

非法时间百分比：

```text
ERROR: invalid time percentage p1: 0.0001 % is outside the supported range for propagation mode (1)
```

GIS 数据缺失：

```text
ERROR: GIS data provider is not configured for terrain elevation lookup
```

输入文件缺失：

```text
ERROR: failed to open input file: examples/case_contour.json
```

输入 JSON 语法错误：

```text
ERROR: invalid input JSON: unexpected token near line 18
```

迭代未收敛：

```text
ERROR: coordination distance iteration failed to converge before reaching the configured distance limit
```

输出文件写入失败：

```text
ERROR: failed to write output file: output/coordination_contour.geojson
```

反经线处理异常：

```text
ERROR: polygon generation failed due to inconsistent longitude unwrapping
```

### 10.3 建议退出码

| 退出码 | 含义 |
| --- | --- |
| `0` | 成功 |
| `1` | 一般执行失败 |
| `2` | 参数错误 |
| `3` | 输入文件错误 |
| `4` | GIS / 数据提供器错误 |
| `5` | 传播模型求解失败 |
| `6` | 输出文件写入失败 |

## 11. 与当前工程的对应关系

当前工程代码中，以下模块已经可以支撑上述命令行接口：

- `p620_propagation_mode_1*.h/.cpp`
- `p620_rain_scatter_mode_2.h/.cpp`
- `p620_gis_path_analysis.h/.cpp`
- `p620_coordination_contour.h/.cpp`

当前尚未提供统一 CLI 可执行文件，因此本文档的作用为：

- 作为命令行帮助文档
- 作为后续 `p620_cli` 的接口规范
- 作为科研/工程验收中的用户操作说明草案

## 12. 建议后续实现项

为使本文档与程序完全一致，建议后续新增统一可执行工具：

```text
p620_cli
```

并实现：

- `--help`
- `contour`
- `single-path`
- `gis-profile`
- 输入 JSON 解析
- JSON/GeoJSON 输出
- 错误码与日志级别控制
