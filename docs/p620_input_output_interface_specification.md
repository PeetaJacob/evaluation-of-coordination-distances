# ITU-R P.620 协调区预测软件输入输出接口说明书

## 1. 输入参数

### 1.1 统一单位规则

本系统输入参数统一采用以下单位，不允许混用：

| 量纲 | 单位 | 说明 |
| --- | --- | --- |
| 频率 | `GHz` | 所有传播模型频率输入统一为 GHz |
| 距离 | `km` | 所有路径、协调距离、剖面距离统一为 km |
| 高度 | `km` | 雨高、地形高程、等效高度统一为 km |
| 损耗 | `dB` | 所有路径损耗、门限损耗统一为 dB |
| 比衰减 | `dB/km` | 大气吸收、雨衰减等统一为 dB/km |
| 增益 | `dB` | 天线增益统一为 dB |
| 角度 | `degree` | 所有外部输入角度统一为 degree |
| 弧度 | `radian` | 仅内部几何中间量使用 |
| 时间百分比 | `%` | `p1`、`p`、`p2` 统一为百分比值 |
| 雨率 | `mm/h` | `R_p2` 统一为 mm/h |
| 水汽密度 | `g/m^3` | `rho`、`rho_0`、`rho_dmin`、`rhoi` |

### 1.2 强类型定义

系统对基础物理量采用强类型封装，定义于 `src/p620_common_types.h`：

| 类型 | 含义 | 单位 |
| --- | --- | --- |
| `FrequencyGHz` | 频率 | `GHz` |
| `DistanceKm` | 距离 | `km` |
| `HeightKm` | 高度 | `km` |
| `AngleDeg` | 角度 | `degree` |
| `AngleRad` | 角度 | `radian` |
| `LatitudeDeg` | 纬度 | `degree` |
| `LongitudeDeg` | 经度 | `degree` |
| `AzimuthDeg` | 方位角 | `degree` |
| `TimePercentage` | 时间百分比 | `%` |
| `Refractivity` | 海平面折射度 | 无量纲工程量 |
| `WaterVapourDensityGm3` | 水汽密度 | `g/m^3` |
| `SpecificAttenuationDbPerKm` | 比衰减 | `dB/km` |
| `LossDb` | 损耗 | `dB` |
| `GainDb` | 增益 | `dB` |
| `RainRateMmPerHour` | 雨率 | `mm/h` |
| `Dimensionless` | 无量纲参数 | 无 |

### 1.3 propagation mode (1) 输入参数

#### 1.3.1 `100 MHz ~ 790 MHz`：`PropagationMode1LowBandInput`

| 名称 | 类型 | 单位 | 合法范围 | 必选 | 对应 P.620 参数 | 说明 |
| --- | --- | --- | --- | --- | --- | --- |
| `f` | `FrequencyGHz` | `GHz` | `0.1 <= f <= 0.79` | 是 | `f` | 频率 |
| `p1` | `TimePercentage` | `%` | `1 <= p1 <= 50` | 是 | `p1` | 时间百分比 |
| `dmin` | `DistanceKm` | `km` | `dmin >= 0` | 是 | `dmin` | 起始协调距离 |
| `dmax1` | `DistanceKm` | `km` | `dmax1 >= dmin` | 是 | `dmax1` | 最大协调距离 |
| `s` | `DistanceKm` | `km` | `s > 0` | 是 | `s` | 迭代步长 |
| `Lb_p1` | `LossDb` | `dB` | 有限实数 | 是 | `Lb(p1)` | required loss |
| `A_h` | `LossDb` | `dB` | 有限实数 | 是 | `A_h` | horizon angle 对应的地形遮蔽附加损耗输入项 |
| `profile` | `std::shared_ptr<const PropagationMode1LowBandPathProfile>` | 无 | 非空 | 是 | 路径分类输入 | 提供 inland/cold sea/warm sea 与 `d_tm` |

#### 1.3.2 `790 MHz ~ 60 GHz`：`PropagationMode1Input`

| 名称 | 类型 | 单位 | 合法范围 | 必选 | 对应 P.620 参数 | 说明 |
| --- | --- | --- | --- | --- | --- | --- |
| `f` | `FrequencyGHz` | `GHz` | `0.79 <= f <= 60` | 是 | `f` | 频率 |
| `p1` | `TimePercentage` | `%` | `0.001 <= p1 <= 50` | 是 | `p1` | 时间百分比 |
| `dmin` | `DistanceKm` | `km` | `dmin >= 0` | 是 | `dmin` | 起始协调距离 |
| `dmax1` | `DistanceKm` | `km` | `dmax1 >= dmin` | 是 | `dmax1` | 最大协调距离 |
| `Lb_p1` | `LossDb` | `dB` | 有限实数 | 是 | `Lb(p1)` | required loss |
| `A_h` | `LossDb` | `dB` | 有限实数 | 是 | `A_h` | 由地形遮蔽或天线地平线损耗输入 |
| `theta_h` | `AngleDeg` | `degree` | 有限实数 | 是 | `theta_h` | horizon angle |
| `N0` | `Refractivity` | 无 | 有限实数 | 是 | `N0` | 海平面折射度 |
| `beta_p` | `Dimensionless` | 无 | `beta_p > 0` | 是 | `beta_p` | 概率参数 |
| `zeta_r` | `AngleDeg` | `degree` | 有限实数 | 是 | `zeta_r` | 路径纬度相关角参数 |
| `d_c` | `DistanceKm` | `km` | `d_c >= 0` | 是 | `d_c` | 海岸距离 |
| `rho_0` | `WaterVapourDensityGm3` | `g/m^3` | `rho_0 >= 0` | 是 | `rho_0` | 海平面水汽密度 |
| `rho_dmin` | `WaterVapourDensityGm3` | `g/m^3` | `rho_dmin >= 0` | 是 | `rho(dmin)` | `dmin` 处水汽密度 |
| `profile` | `std::shared_ptr<const PropagationMode1Profile>` | 无 | 非空 | 是 | `rhoi`, `dlm`, `dtm` | 提供逐公里迭代剖面 |

#### 1.3.3 `PropagationMode1Point`

该结构体由 `profile` 提供，用于 `790 MHz ~ 60 GHz` 每个 `d_i` 的迭代输入。

| 名称 | 类型 | 单位 | 合法范围 | 必选 | 对应 P.620 参数 | 说明 |
| --- | --- | --- | --- | --- | --- | --- |
| `di` | `DistanceKm` | `km` | 必须与当前迭代距离一致 | 是 | `d_i` | 迭代距离 |
| `rhoi` | `WaterVapourDensityGm3` | `g/m^3` | `rhoi >= 0` | 是 | `rho_i` | 当前距离水汽密度 |
| `dlm` | `DistanceKm` | `km` | 建议 `dlm >= 0` | 是 | `d_lm` | 最长 inland 距离 |
| `dtm` | `DistanceKm` | `km` | 建议 `dtm >= 0` | 是 | `d_tm` | 最长 land 距离 |

#### 1.3.4 `60 GHz ~ 105 GHz`：`PropagationMode1_60To105Input`

| 名称 | 类型 | 单位 | 合法范围 | 必选 | 对应 P.620 参数 | 说明 |
| --- | --- | --- | --- | --- | --- | --- |
| `f` | `FrequencyGHz` | `GHz` | `60 <= f <= 105` | 是 | `f` | 频率 |
| `p` | `TimePercentage` | `%` | `0.001 <= p <= 50` | 是 | `p` | 时间百分比 |
| `dmin` | `DistanceKm` | `km` | `dmin > 0` | 是 | `dmin` | 起始协调距离 |
| `dmax1` | `DistanceKm` | `km` | `dmax1 >= dmin` | 是 | `dmax1` | 最大主轮廓距离 |
| `s` | `DistanceKm` | `km` | 必须等于 `1` | 是 | `s` | 迭代步长 |
| `A_h` | `LossDb` | `dB` | 有限实数 | 是 | `A_h` | 地平线附加损耗 |
| `Lb_p` | `LossDb` | `dB` | 有限实数 | 是 | `Lb(p)` | main/supplementary required loss |
| `Lbq_p` | `LossDb` | `dB` | 有限实数 | 是 | `Lbq(p)` | auxiliary required loss |
| `contour_type` | `PropagationMode1_60To105ContourType` | 无 | `MainOrSupplementary` / `Auxiliary` | 是 | 轮廓类型 | 指定主轮廓或辅助轮廓求解 |
| `d1` | `DistanceKm` | `km` | 辅助轮廓时要求 `d1 >= dmin` | 条件必选 | `d1` | 辅助轮廓上限距离 |

### 1.4 propagation mode (2) 输入参数

#### 1.4.1 `RainScatterMode2Input`

| 名称 | 类型 | 单位 | 合法范围 | 必选 | 对应 P.620 参数 | 说明 |
| --- | --- | --- | --- | --- | --- | --- |
| `f` | `FrequencyGHz` | `GHz` | `1 <= f <= 40.5` | 是 | `f` | 频率 |
| `p2` | `TimePercentage` | `%` | `0.001 <= p2 <= 10` | 是 | `p2` | 时间百分比 |
| `dmin` | `DistanceKm` | `km` | 必须等于 `55` | 是 | `dmin` | 最小协调距离 |
| `s` | `DistanceKm` | `km` | 必须等于 `1` | 是 | `s` | 主轮廓迭代步长 |
| `dmax2` | `DistanceKm` | `km` | `dmax2 > 0` | 是 | `dmax2` | 最大搜索距离 |
| `R_p2` | `RainRateMmPerHour` | `mm/h` | `R_p2 >= 0`，内部归一化下限 `0.1` | 是 | `R_p2` | rain rate |
| `gamma_R` | `SpecificAttenuationDbPerKm` | `dB/km` | `gamma_R > 0` | 是 | `gamma_R` | 雨衰减比衰减 |
| `h_R` | `HeightKm` | `km` | `h_R >= 0` | 是 | `h_R` | 雨高 |
| `rho` | `WaterVapourDensityGm3` | `g/m^3` | `rho >= 0` | 是 | `rho` | 水汽密度 |
| `epsilon` | `AngleDeg` | `degree` | 必须为有限正角；不得逼近 `0` | 是 | `epsilon` | elevation angle |
| `epsilon_s` | `AngleDeg` | `degree` | 必须为有限正角；不得逼近 `0` | 是 | `epsilon_s` | 散射相关 elevation angle |
| `G_T` | `GainDb` | `dB` | 有限实数 | 是 | `G_T` | antenna gain |
| `Lb_p2` | `LossDb` | `dB` | 有限实数 | 是 | `Lb(p2)` | required loss |
| `r_E` | `DistanceKm` | `km` | `r_E > 0` | 是 | `r_E` | 等效地球半径 |
| `antenna_pattern` | `std::shared_ptr<const TerrestrialAntennaPattern>` | 无 | 辅助轮廓时非空 | 条件必选 | 天线方向图 | 用于 `G_nu` 求值 |

#### 1.4.2 辅助轮廓附加输入

`RainScatterMode2AuxiliaryContourCalculator::calculate` 额外需要：

| 名称 | 类型 | 单位 | 合法范围 | 必选 | 对应 P.620 参数 | 说明 |
| --- | --- | --- | --- | --- | --- | --- |
| `main_contour` | `RainScatterMode2MainContourResult` | 无 | 必须为有效主轮廓结果 | 是 | 主轮廓结果 | 作为辅助轮廓基准 |
| `phi` | `AngleDeg` | `degree` | 有限实数 | 是 | `phi` | 参考方位角 |
| `omega_step` | `AngleDeg` | `degree` | `omega_step > 0` | 是 | `omega` 采样步长 | 辅助轮廓角采样间隔 |

### 1.5 GIS 与协调区输入参数

#### 1.5.1 `GreatCirclePathRequest`

| 名称 | 类型 | 单位 | 合法范围 | 必选 | 对应 P.620 参数 | 说明 |
| --- | --- | --- | --- | --- | --- | --- |
| `earth_station.latitude` | `LatitudeDeg` | `degree` | `-90 <= latitude <= 90` | 是 | 地球站纬度 | earth station latitude |
| `earth_station.longitude` | `LongitudeDeg` | `degree` | `-180 <= longitude <= 180` | 是 | 地球站经度 | WGS84 经度 |
| `azimuth` | `AzimuthDeg` | `degree` | 有限实数 | 是 | 方位角 | 大圆路径方位角 |
| `path_distance` | `DistanceKm` | `km` | `path_distance > 0` | 是 | 路径长度 | GIS 分析距离 |

#### 1.5.2 `GisPathAnalysisOptions`

| 名称 | 类型 | 单位 | 合法范围 | 必选 | 对应 P.620 参数 | 说明 |
| --- | --- | --- | --- | --- | --- | --- |
| `sample_step` | `DistanceKm` | `km` | `sample_step > 0` | 否 | 采样步长 | 默认 `1 km` |
| `coastal_buffer_km` | `DistanceKm` | `km` | `coastal_buffer_km >= 0` | 否 | inland 判定缓冲 | 默认 `0` |
| `station_height_agl` | `HeightKm` | `km` | 有限实数 | 否 | 站高 | 用于 terrain shielding |
| `effective_earth_radius_km` | `DistanceKm` | `km` | `effective_earth_radius_km > 0` | 否 | `r_E` 类工程参数 | 默认 `8500` |

#### 1.5.3 `CoordinationContourRequest`

| 名称 | 类型 | 单位 | 合法范围 | 必选 | 对应 P.620 参数 | 说明 |
| --- | --- | --- | --- | --- | --- | --- |
| `earth_station.latitude` | `LatitudeDeg` | `degree` | `-90 <= latitude <= 90` | 是 | 地球站纬度 | earth station latitude |
| `earth_station.longitude` | `LongitudeDeg` | `degree` | `-180 <= longitude <= 180` | 是 | 地球站经度 | WGS84 经度 |
| `analysis_distance` | `DistanceKm` | `km` | `analysis_distance > 0` | 是 | 外部分析半径 | 协调区计算上限 |
| `gis_options` | `GisPathAnalysisOptions` | 无 | 满足上表约束 | 是 | GIS 分析选项 | 路径采样与地形分析参数 |

### 1.6 用户重点参数对照表

以下参数为本项目中最常用且必须明确的工程输入项。

| 工程名称 | 实现字段 | 类型 | 单位 | 合法范围 | 对应 P.620 参数 |
| --- | --- | --- | --- | --- | --- |
| 频率 | `f` | `FrequencyGHz` | `GHz` | 依频段分段约束 | `f` |
| 时间百分比 | `p1` / `p` / `p2` | `TimePercentage` | `%` | 依模型分段约束 | `p1` / `p` / `p2` |
| 地球站纬度 | `earth_station.latitude` | `LatitudeDeg` | `degree` | `[-90, 90]` | 地球站位置 |
| horizon angle | `theta_h` | `AngleDeg` | `degree` | 有限实数 | `theta_h` |
| rain rate | `R_p2` | `RainRateMmPerHour` | `mm/h` | `R_p2 >= 0` | `R_p2` |
| `dlm` | `PropagationMode1Point::dlm` | `DistanceKm` | `km` | 建议 `>= 0` | `d_lm` |
| `dtm` | `PropagationMode1Point::dtm` / `PropagationMode1LowBandPathPoint::d_tm` | `DistanceKm` | `km` | 建议 `>= 0` | `d_tm` |
| antenna gain | `G_T` / `G_nu` | `GainDb` | `dB` | 有限实数 | `G_T` / `G_nu` |
| elevation angle | `epsilon` / `epsilon_s` | `AngleDeg` | `degree` | 必须为正且不得逼近 `0` | `epsilon` / `epsilon_s` |
| required loss | `Lb_p1` / `Lb_p` / `Lbq_p` / `Lb_p2` | `LossDb` | `dB` | 有限实数 | `Lb(p1)` / `Lb(p)` / `Lbq(p)` / `Lb(p2)` |

## 2. 输出参数

### 2.1 mode (1) 输出

#### 2.1.1 `PropagationMode1Output`

| 名称 | 类型 | 单位 | 说明 |
| --- | --- | --- | --- |
| `d1` | `DistanceKm` | `km` | 协调距离 |
| `L3` | `LossDb` | `dB` | 公式 `(26)` 结果 |
| `L4` | `LossDb` | `dB` | 公式 `(30)` 结果 |
| `L5` | `LossDb` | `dB` | 最终迭代点公式 `(40)` 结果 |
| `L6` | `LossDb` | `dB` | 最终迭代点公式 `(41)` 结果 |
| `reached_dmax1` | `bool` | 无 | 是否因达到 `dmax1` 终止 |
| `final_iteration_index` | `std::size_t` | 无 | 最终迭代序号 |
| `iterations` | `std::vector<PropagationMode1IterationResult>` | 无 | 全部迭代记录 |

#### 2.1.2 `PropagationMode1LowBandOutput`

| 名称 | 类型 | 单位 | 说明 |
| --- | --- | --- | --- |
| `L1` | `LossDb` | `dB` | 公式 `(14)` 结果 |
| `d1` | `DistanceKm` | `km` | 协调距离 |
| `reached_dmax1` | `bool` | 无 | 是否因达到 `dmax1` 终止 |
| `final_iteration_index` | `std::size_t` | 无 | 最终迭代序号 |
| `iterations` | `std::vector<PropagationMode1LowBandIterationResult>` | 无 | 全部迭代记录 |

#### 2.1.3 `PropagationMode1_60To105Output`

| 名称 | 类型 | 单位 | 说明 |
| --- | --- | --- | --- |
| `contour_type` | 枚举 | 无 | 主轮廓或辅助轮廓 |
| `d1` | `DistanceKm` | `km` | 主轮廓协调距离 |
| `dq` | `DistanceKm` | `km` | 辅助轮廓协调距离 |
| `di_final` | `DistanceKm` | `km` | 最终迭代距离 |
| `L9` | `LossDb` | `dB` | 最终迭代损耗 |
| `reached_distance_limit` | `bool` | 无 | 是否因距离上限终止 |
| `final_iteration_index` | `std::size_t` | 无 | 最终迭代序号 |
| `iterations` | `std::vector<PropagationMode1_60To105IterationResult>` | 无 | 全部迭代记录 |

### 2.2 mode (2) 输出

#### 2.2.1 `RainScatterMode2MainContourResult`

| 名称 | 类型 | 单位 | 说明 |
| --- | --- | --- | --- |
| `d_r` | `DistanceKm` | `km` | mode (2) coordination distance |
| `d_e` | `DistanceKm` | `km` | 主轮廓相关几何距离 |
| `L_r` | `LossDb` | `dB` | 最终主轮廓损耗 |
| `terminated_by_L_r` | `bool` | 无 | 是否因 `L_r < Lb_p2` 终止 |
| `terminated_by_dmin` | `bool` | 无 | 是否因退化至 `dmin` 终止 |
| `iterations` | `std::vector<RainScatterMode2IterationResult>` | 无 | 全部迭代记录 |

#### 2.2.2 `RainScatterMode2AuxiliaryContourResult`

| 名称 | 类型 | 单位 | 说明 |
| --- | --- | --- | --- |
| `phi` | `AngleDeg` | `degree` | 辅助轮廓参考角 |
| `b` | `DistanceKm` | `km` | 辅助轮廓基线 |
| `points` | `std::vector<RainScatterMode2AuxiliaryContourPoint>` | 无 | 辅助轮廓采样点 |

### 2.3 协调区综合输出

#### 2.3.1 `CoordinationContourResult`

| 名称 | 类型 | 单位 | 说明 |
| --- | --- | --- | --- |
| `samples[i].azimuth` | `AzimuthDeg` | `degree` | 方位角，覆盖 `0~359` |
| `samples[i].d_mode_1` | `DistanceKm` | `km` | 该方向 mode (1) 协调距离 |
| `samples[i].d_mode_2` | `DistanceKm` | `km` | 该方向 mode (2) 协调距离 |
| `samples[i].d_coordination` | `DistanceKm` | `km` | `max(d_mode_1, d_mode_2)` |
| `samples[i].boundary_point` | `GeoCoordinateDeg` | `degree` | 边界点坐标 |
| `polygon.exterior_ring` | `std::vector<GeoCoordinateDeg>` | `degree` | 协调区 polygon 外环 |
| `polygon.crosses_antimeridian` | `bool` | 无 | 是否跨越反经线 |

### 2.4 GIS 输出

#### 2.4.1 `GisPathAnalysisResult`

| 名称 | 类型 | 单位 | 说明 |
| --- | --- | --- | --- |
| `d_c` | `DistanceKm` | `km` | 海岸距离 |
| `d_lm` | `DistanceKm` | `km` | 最长 inland 距离 |
| `d_tm` | `DistanceKm` | `km` | 最长 land 距离 |
| `terrain_shielding.maximum_elevation_angle` | `AngleDeg` | `degree` | 视在线中最大仰角 |
| `terrain_shielding.horizon_distance` | `DistanceKm` | `km` | 地平线点距离 |
| `terrain_shielding.terrain_shielded` | `bool` | 无 | 是否存在正遮蔽角 |

## 3. GeoJSON 输出格式

### 3.1 输出对象

GeoJSON 导出由 `CoordinationGeoJsonExporter::export_feature_collection` 提供，输出为 `FeatureCollection` 字符串。

### 3.2 几何与属性约定

| 字段 | 类型 | 单位 | 说明 |
| --- | --- | --- | --- |
| `type` | `string` | 无 | 固定为 `FeatureCollection` |
| `features[0].type` | `string` | 无 | 固定为 `Feature` |
| `features[0].properties.crs` | `string` | 无 | 固定为 `WGS84` |
| `features[0].properties.earth_station_longitude` | `number` | `degree` | 地球站经度 |
| `features[0].properties.earth_station_latitude` | `number` | `degree` | 地球站纬度 |
| `features[0].properties.analysis_distance_km` | `number` | `km` | 分析半径 |
| `features[0].properties.crosses_antimeridian` | `boolean` | 无 | 是否跨反经线 |
| `features[0].geometry.type` | `string` | 无 | 固定为 `Polygon` |
| `features[0].geometry.coordinates` | `number[][][]` | `degree` | `[longitude, latitude]` 顺序 |

### 3.3 坐标规则

- 坐标基准：WGS84。
- 坐标顺序：`[longitude, latitude]`。
- 外环必须闭合，最后一个点重复第一个点。
- 为避免跨越 `±180°` 时折线断裂，polygon 采用经度连续展开策略。

## 4. 错误处理

### 4.1 错误类型

当前实现主要通过 C++ 异常报告错误：

| 异常类型 | 触发条件 |
| --- | --- |
| `std::invalid_argument` | 参数越界、空指针、非有限数值、数值不稳定输入 |
| `std::out_of_range` | 剖面索引超界、数据仓库不存在指定字段 |
| `std::logic_error` | 未实现的插值方法或内部逻辑分支非法 |

### 4.2 非法频率

| 模块 | 频率错误条件 | 处理方式 |
| --- | --- | --- |
| `PropagationMode1LowBandInput` | `f < 0.1` 或 `f > 0.79` | 抛出 `std::invalid_argument` |
| `PropagationMode1Input` | `f < 0.79` 或 `f > 60` | 抛出 `std::invalid_argument` |
| `PropagationMode1_60To105Input` | `f < 60` 或 `f > 105` | 抛出 `std::invalid_argument` |
| `RainScatterMode2Input` | `f < 1` 或 `f > 40.5` | 抛出 `std::invalid_argument` |
| mode (2) 公式 `(73)` | 当 `C_b != 0` 且 `f > 40` | 抛出 `std::invalid_argument` |

### 4.3 非法时间百分比

| 模块 | 时间百分比错误条件 | 处理方式 |
| --- | --- | --- |
| `PropagationMode1LowBandInput` | `p1 < 1` 或 `p1 > 50` | 抛出 `std::invalid_argument` |
| `PropagationMode1Input` | `p1 < 0.001` 或 `p1 > 50` | 抛出 `std::invalid_argument` |
| `PropagationMode1_60To105Input` | `p < 0.001` 或 `p > 50` | 抛出 `std::invalid_argument` |
| `RainScatterMode2Input` | `p2 < 0.001` 或 `p2 > 10` | 抛出 `std::invalid_argument` |

### 4.4 迭代失败

当前版本未定义单独的“迭代失败”异常状态，原因如下：

- 所有求解器均设置确定性终止边界。
- mode (1) 与 mode (2) 不存在无上界迭代。
- 若输入剖面不足、路径不一致或距离上限非法，系统通过输入校验或剖面访问异常中止。

实际行为如下：

| 场景 | 当前行为 |
| --- | --- |
| 阈值未达到但达到 `dmax1` / `d1` / `dmin` | 正常返回结果，并通过布尔标志说明终止原因 |
| `profile` 不包含所需 `d_i` | 抛出 `std::out_of_range` |
| `di` 与剖面距离不一致 | 抛出 `std::invalid_argument` |

### 4.5 GIS 数据缺失

| 场景 | 当前行为 |
| --- | --- |
| `ElevationProvider` 为空 | 抛出 `std::invalid_argument` |
| `SurfaceClassifier` 为空 | 抛出 `std::invalid_argument` |
| 路径采样结果为空 | 抛出 `std::invalid_argument` |
| 坐标非法 | 抛出 `std::invalid_argument` |
| 外部 gridded field 未注册 | 抛出 `std::out_of_range` |

说明：

- 当前 GIS 模块通过接口注入地形和海陆分类，不依赖硬编码外部文件。
- 若外部数据源未提供数据，错误由对应 provider 或 repository 抛出。

## 5. 示例输入

### 5.1 `790 MHz ~ 60 GHz` mode (1) 输入示例

```cpp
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
    .profile = profile
};
```

### 5.2 mode (2) 输入示例

```cpp
p620::RainScatterMode2Input input{
    .f = p620::FrequencyGHz{18.0},
    .p2 = p620::TimePercentage{0.01},
    .dmin = p620::DistanceKm{55.0},
    .s = p620::DistanceKm{1.0},
    .dmax2 = p620::DistanceKm{360.0},
    .R_p2 = p620::RainRateMmPerHour{5.0},
    .gamma_R = p620::SpecificAttenuationDbPerKm{0.85},
    .h_R = p620::HeightKm{4.5},
    .rho = p620::WaterVapourDensityGm3{7.5},
    .epsilon = p620::AngleDeg{12.0},
    .epsilon_s = p620::AngleDeg{12.0},
    .G_T = p620::GainDb{42.0},
    .Lb_p2 = p620::LossDb{185.0},
    .r_E = p620::DistanceKm{8500.0},
    .antenna_pattern = antenna_pattern
};
```

### 5.3 协调区请求输入示例

```cpp
p620::CoordinationContourRequest request{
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
    }
};
```

## 6. 示例输出

### 6.1 mode (1) 输出示例

```cpp
p620::PropagationMode1Output output{
    .d1 = p620::DistanceKm{10.0},
    .L3 = p620::LossDb{45.123},
    .L4 = p620::LossDb{37.456},
    .L5 = p620::LossDb{46.001},
    .L6 = p620::LossDb{38.774},
    .reached_dmax1 = false,
    .final_iteration_index = 0
};
```

### 6.2 mode (2) 输出示例

```cpp
p620::RainScatterMode2MainContourResult result{
    .d_r = p620::DistanceKm{120.0},
    .d_e = p620::DistanceKm{54.2},
    .L_r = p620::LossDb{186.4},
    .terminated_by_L_r = true,
    .terminated_by_dmin = false
};
```

### 6.3 协调区输出示例

```cpp
p620::CoordinationContourSample sample{
    .azimuth = p620::AzimuthDeg{90.0},
    .d_mode_1 = p620::DistanceKm{84.0},
    .d_mode_2 = p620::DistanceKm{76.0},
    .d_coordination = p620::DistanceKm{84.0},
    .boundary_point = p620::GeoCoordinateDeg{
        .latitude = p620::LatitudeDeg{35.001},
        .longitude = p620::LongitudeDeg{120.920}
    }
};
```

### 6.4 GeoJSON 输出示例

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

## 附录 A：接口实现边界

- 本文档仅描述当前仓库已实现的输入输出接口。
- mode (1) 与 mode (2) 的组合策略位于 `CoordinationContourGenerator`，采用 `max(d_mode_1, d_mode_2)`。
- P.836/P.837/P.838/P.839 当前仅实现统一 provider、插值与缓存接口，不内置正式外部数据库。
