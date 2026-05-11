# ITU-R P.620 协调区预测系统软件设计说明书

## 1. 项目概述

### 1.1 项目目标

本系统用于地球站周围协调区预测，服务对象为 100 MHz 至 105 GHz 频段内的干扰协调分析、工程设计校核和科研建模验证。系统目标如下：

- 按 ITU-R P.620 建议书实现协调距离计算核心传播模型。
- 支持对地球站周围 `0°~359°` 全方位协调距离求解。
- 支持 GIS 路径分析、海陆分类、地形遮蔽分析以及协调区 polygon 生成。
- 支持导出可直接导入 QGIS 的 GeoJSON 结果。
- 为后续接入 P.836、P.837、P.838、P.839 gridded database 提供统一接口。

### 1.2 适用频段

系统当前实现覆盖以下频段与模型范围：

- `100 MHz ~ 790 MHz`：ITU-R P.620 Attachment 2 Section 2，propagation mode (1)。
- `790 MHz ~ 60 GHz`：ITU-R P.620 Attachment 2 Section 3，propagation mode (1)。
- `60 GHz ~ 105 GHz`：ITU-R P.620 Attachment 2 Section 4，propagation mode (1)。
- `1 GHz ~ 40.5 GHz`：ITU-R P.620 Attachment 3，propagation mode (2) hydrometeor scatter。

系统面向的总体协调区预测频段为 `100 MHz ~ 105 GHz`。其中 mode (2) 的适用范围受 Attachment 3 本身约束。

### 1.3 实现依据

系统实现依据如下：

- Recommendation ITU-R P.620-7
  - Attachment 2 Section 2，公式 `(14)~(18)`
  - Attachment 2 Section 3，公式 `(20)~(41)`
  - Attachment 2 Section 4，公式 `(43)~(49)`
  - Attachment 3，公式 `(50)~(77)`，以及辅助轮廓相关几何公式 `(78)~(82)`
- 系统级 GIS 与环境参数接口设计同时考虑以下建议书的后续接入：
  - ITU-R P.836
  - ITU-R P.837
  - ITU-R P.838
  - ITU-R P.839

### 1.4 使用的 ITU-R 建议书

当前软件已实现或预留统一接口的建议书如下：

- `P.620`：协调距离预测主模型与协调区生成。
- `P.836`：水汽相关 gridded data 接口。
- `P.837`：降雨率 gridded data 接口。
- `P.838`：雨衰系数 `k`、`alpha` gridded data 接口。
- `P.839`：雨高与零度层高度 gridded data 接口。

## 2. 系统架构

### 2.1 模块划分

系统采用模块化 C++20 设计，当前模块如下：

- `src/p620_common_types.h`
  - 强类型基础物理量定义。
- `src/p620_propagation_mode_1_low_band.*`
  - `100 MHz ~ 790 MHz` mode (1)。
- `src/p620_propagation_mode_1.*`
  - `790 MHz ~ 60 GHz` mode (1)。
- `src/p620_propagation_mode_1_60_to_105.*`
  - `60 GHz ~ 105 GHz` mode (1)。
- `src/p620_rain_scatter_mode_2.*`
  - hydrometeor scatter，主轮廓与辅助轮廓。
- `src/p620_gis_path_analysis.*`
  - 大圆路径采样、海陆分类、地形剖面、`d_c`、`d_lm`、`d_tm` 与 terrain shielding。
- `src/p620_coordination_contour.*`
  - 全方位协调距离求解、polygon 构建、GeoJSON 导出。
- `src/p620_itu_recommendation_data.*`
  - P.836/P.837/P.838/P.839 统一数据提供器、插值与缓存框架。

### 2.2 数据流

系统的主数据流如下：

1. 输入地球站位置、方位角或全方位扫描请求、分析距离、传播参数。
2. GIS 模块依据地球站位置和方位角进行大圆路径采样。
3. GIS 模块生成 terrain profile，并计算：
   - `d_c`
   - `d_lm`
   - `d_tm`
   - terrain shielding
4. 将 GIS 输出转换为传播模型输入：
   - mode (1) 使用 `d_c`、`d_lm`、`d_tm`、`rhoi`、`rho_0`、`rho_dmin` 等参数。
   - mode (2) 使用雨散射、天线方向图、等效地球半径与雨高参数。
5. mode (1) 与 mode (2) 分别迭代求解协调距离。
6. 协调区轮廓模块对 `0°~359°` 每个方向计算：
   - `d_mode_1`
   - `d_mode_2`
   - `d_coordination = max(d_mode_1, d_mode_2)`
7. polygon builder 生成 WGS84 坐标 polygon。
8. GeoJSON exporter 输出可直接导入 QGIS 的结果。

### 2.3 类关系

核心类关系如下：

- mode (1)
  - `PropagationMode1Profile`
  - `VectorPropagationMode1Profile`
  - `PropagationMode1Model`
  - `PropagationMode1IterativeSolver`
- 低频 mode (1)
  - `PropagationMode1LowBandPathProfile`
  - `SegmentedPropagationMode1LowBandPathProfile`
  - `PropagationMode1LowBandModel`
  - `PropagationMode1LowBandIterativeSolver`
- 60~105 GHz mode (1)
  - `PropagationMode1_60To105AbsorptionCalculator`
  - `PropagationMode1_60To105Model`
  - `PropagationMode1_60To105IterativeSolver`
- mode (2)
  - `TerrestrialAntennaPattern`
  - `RainScatterMode2Model`
  - `RainScatterMode2IterativeSolver`
  - `RainScatterMode2AuxiliaryContourCalculator`
- GIS
  - `ElevationProvider`
  - `SurfaceClassifier`
  - `GreatCircleSampler`
  - `TerrainProfileBuilder`
  - `PathMetricCalculator`
  - `GisPathAnalyzer`
- 协调区轮廓
  - `CoordinationDistanceEvaluator`
  - `CoordinationContourGenerator`
  - `CoordinationPolygonBuilder`
  - `CoordinationGeoJsonExporter`
- ITU-R 数据接口
  - `GridFieldRepository`
  - `GridInterpolator2D`
  - `GridFieldCache`
  - `P836GriddedProvider`
  - `P837GriddedProvider`
  - `P838GriddedProvider`
  - `P839GriddedProvider`

### 2.4 核心算法模块

核心算法模块包括：

- mode (1) 低频段经验传播损耗计算。
- mode (1) `790 MHz ~ 60 GHz` 大气气体吸收、导波与对流层散射联合阈值判定。
- mode (1) `60 GHz ~ 105 GHz` 大气吸收主导传播计算。
- mode (2) 雨散射主轮廓与辅助轮廓求解。
- 大圆路径采样与路径剖面构建。
- 海陆段分类与 inland 判定。
- terrain shielding 地平线角提取。
- 协调区 polygon 折线闭合与跨经线连续性处理。

## 3. propagation mode (1)

### 3.1 使用范围

mode (1) 当前分三段实现：

- `100 MHz ~ 790 MHz`
  - Attachment 2 Section 2
  - 适用于 inland、cold sea、warm sea 以及 land/sea 混合路径
- `790 MHz ~ 60 GHz`
  - Attachment 2 Section 3
  - 适用于基于 `L3`、`L4`、`L5`、`L6` 的协调距离求解
- `60 GHz ~ 105 GHz`
  - Attachment 2 Section 4
  - 适用于高频段大气吸收主导情形

### 3.2 公式来源

#### 3.2.1 `100 MHz ~ 790 MHz`

- `L1`：公式 `(14)`
- `d_i`：公式 `(15)`
- `L_bl`：公式 `(16)`
- `L_bs`：公式 `(17a)`、`(17b)`
- land/sea 插值 `L2`：公式 `(18)`

#### 3.2.2 `790 MHz ~ 60 GHz`

- `gamma_o`：公式 `(20a)`、`(20b)`
- `gamma_w`：公式 `(21)`
- `gamma_wt`、`A_w`：公式 `(22a)`、`(22b)`
- `gamma_d`：公式 `(23)`
- `A_c`：公式 `(24)`
- `A1`：公式 `(25)`
- `L3`：公式 `(26)`
- `epsilon_L`：公式 `(27)`
- `L_f`：公式 `(28)`
- `A2`：公式 `(29)`
- `L4`：公式 `(30)`
- `d_i`：公式 `(31)`
- `A_g`：公式 `(32)`
- `tau`：公式 `(33)`
- `mu1`：公式 `(34)`
- `mu2`：公式 `(35)`、`(36)`
- `mu4`：公式 `(37a)`、`(37b)`
- `beta`：公式 `(38)`
- `Gamma`：公式 `(39)`
- `L5`：公式 `(40)`
- `L6`：公式 `(41)`

#### 3.2.3 `60 GHz ~ 105 GHz`

- `gamma_om`：公式 `(43a)`、`(43b)`
- `gamma_wm`：公式 `(44)`
- `gamma_gm`：公式 `(45)`
- `L7`：公式 `(46)`
- `L8`、`L8q`：公式 `(47a)`、`(47b)`
- `d_i`：公式 `(48)`
- `L9`：公式 `(49)`

### 3.3 实现方法

#### 3.3.1 低频段实现

低频段采用显式路径分类设计：

- `PropagationMode1LowBandPathClassification::Inland`
- `PropagationMode1LowBandPathClassification::ColdSea`
- `PropagationMode1LowBandPathClassification::WarmSea`

通过 `SegmentedPropagationMode1LowBandPathProfile` 描述路径段结构，并在每次迭代时生成：

- 当前 `d_i`
- 最长陆地区段 `d_tm`
- 有效海区分类
- `all_inland` / `all_sea` / `mixed_land_sea`

对混合路径，按照公式 `(18)` 完成 `L_bl` 与 `L_bs` 间插值。

#### 3.3.2 `790 MHz ~ 60 GHz` 实现

该段实现严格区分：

- `L3`
- `L4`
- `L5`
- `L6`

其中：

- `L3` 与 `L4` 为预计算阈值。
- `L5` 为随 `d_i` 迭代变化的导波传播损耗判据。
- `L6` 为随 `d_i` 迭代变化的对流层散射传播损耗判据。

实现结构分为两层：

- `PropagationMode1Model::precompute`
  - 完成公式 `(20)~(30)` 的预计算。
- `PropagationMode1Model::evaluate_iteration`
  - 完成公式 `(31)~(41)` 的单步计算。

输入路径由 `PropagationMode1Profile` 抽象提供，当前使用 `VectorPropagationMode1Profile` 存储每个 `d_i` 对应的：

- `rhoi`
- `dlm`
- `dtm`

#### 3.3.3 `60 GHz ~ 105 GHz` 实现

高频段采用吸收计算与迭代求解解耦设计：

- `PropagationMode1_60To105AbsorptionCalculator`
  - 负责公式 `(43)~(45)`
- `PropagationMode1_60To105Model`
  - 负责公式 `(46)~(49)`
- `PropagationMode1_60To105IterativeSolver`
  - 负责主轮廓或辅助轮廓的终止判断

系统显式区分：

- 主/补充轮廓
- 辅助轮廓

其中辅助轮廓使用 `L8q` 与 `d1` 作为终止边界。

### 3.4 迭代流程

#### 3.4.1 `100 MHz ~ 790 MHz`

迭代流程如下：

1. 计算 `L1`，公式 `(14)`。
2. 从 `d_i = dmin` 开始，以步长 `s` 迭代，当前实现可配置，测试采用 `1 km`。
3. 计算 `L2`。
4. 当 `L2 >= L1` 时停止。
5. 若达到 `dmax1` 仍未满足阈值，则以 `dmax1` 作为终止距离。

#### 3.4.2 `790 MHz ~ 60 GHz`

迭代流程如下：

1. 根据公式 `(20)~(30)` 计算 `L3` 与 `L4`。
2. 从 `d_i = dmin` 开始，采用 `1 km` 固定步长。
3. 对每个 `d_i`：
   - 获取 `rhoi`、`dlm`、`dtm`
   - 更新公式 `(32)` 中的 `sum gamma_w(rho_n) * s`
   - 计算 `L5`
   - 计算 `L6`
4. 当且仅当同时满足以下条件时停止：
   - `L5 >= L3`
   - `L6 >= L4`
5. 若达到 `dmax1` 仍未同时满足，则以 `dmax1` 作为终止距离 `d1`。

#### 3.4.3 `60 GHz ~ 105 GHz`

迭代流程如下：

1. 计算 `gamma_gm`、`L7`、`L8`、`L8q`。
2. 从 `d_i = dmin` 开始，以 `1 km` 固定步长迭代。
3. 计算 `L9`。
4. 主轮廓：
   - 当 `L9 >= L8` 时停止。
   - 若达到 `dmax1` 则停止。
5. 辅助轮廓：
   - 当 `L9 >= L8q` 时停止。
   - 若达到输入 `d1` 则停止。

## 4. propagation mode (2)

### 4.1 雨散射模型

mode (2) 基于 Attachment 3 hydrometeor scatter 实现，主要公式覆盖 `(52)~(77)`。当前实现结构如下：

- `RainScatterMode2Model`
  - 负责单点 `r_i` 处公式项求值
- `RainScatterMode2IterativeSolver`
  - 负责主轮廓协调距离 `d_r`
- `RainScatterMode2AuxiliaryContourCalculator`
  - 负责辅助轮廓

当前代码中显式保留并输出以下关键中间量：

- `d_c`，公式 `(52)`
- `eta`，公式 `(53)`
- `r_m`，公式 `(54)`
- `gamma_o`，公式 `(55)`
- `gamma_wv`，公式 `(56)`
- `delta`
- `h_m`
- `r_t`
- `r_r`
- `d_e`
- `h_c`
- `Gamma_1`
- `Gamma_2`
- `Gamma_a`
- `Gamma_b`
- `C_a`
- `C_b`
- `C`
- `S`
- `ten_log_S`
- `d_to`
- `d_tv`
- `d_ro`
- `d_rv`
- `A_g`
- `L_r`

### 4.2 辅助轮廓

辅助轮廓实现支持：

- 不同方位角 `phi`
- 辅助轮廓角步长 `omega_step`
- 天线方向图接口 `TerrestrialAntennaPattern`

辅助轮廓几何求解使用：

- `psi_1`：公式 `(78)`
- `psi_2`：公式 `(79)`
- `psi`：公式 `(80)`
- `d`：公式 `(81)`
- `theta_d`：公式 `(82)`

辅助轮廓计算中，`G_nu` 通过 `antenna_pattern->gain(nu)` 取得，从而支持工程上不同方向图实现。

### 4.3 计算流程

主轮廓计算流程如下：

1. 以 `r_i = dmax2` 为起点，从远距离向近距离迭代。
2. 当前实现采用 `1 km` 主步长。
3. 对每个 `r_i` 计算 `L_r`。
4. 当 `L_r < Lb_p2` 时，取上一步结果作为协调距离。
5. 若迭代至 `dmin = 55 km` 仍未满足，则以 `dmin` 为终止结果。

辅助轮廓流程如下：

1. 根据主轮廓结果生成辅助轮廓半基线 `b`。
2. 按 `omega_step` 对角域采样。
3. 对每个方向迭代 `r_b`，计算 `psi`、`nu`、`G_nu`、`L_r`。
4. 当满足辅助轮廓损耗条件时停止。
5. 对于与主轮廓重合或退化到 `dmin` 的情形，显式输出状态标志。

## 5. GIS 模块

### 5.1 路径采样

GIS 模块使用 `GreatCircleSampler` 实现大圆路径采样。输入为：

- 地球站坐标 `GeoCoordinateDeg`
- 方位角 `azimuth`
- 路径长度 `path_distance`
- 采样步长 `sample_step`

实现特点如下：

- 使用球面大圆公式进行逐点采样。
- 输出 `GreatCirclePathSample` 序列。
- 若末步不能整除路径长度，则补充终点样本。
- 当前 polygon 与路径分析坐标系为 WGS84 经度/纬度。

### 5.2 海陆分类

海陆分类由 `SurfaceClassifier` 抽象提供。当前实现支持以下工程模式：

- 函数式分类器 `FunctionSurfaceClassifier`
- 后续接入 GDAL、矢量海岸线或栅格海陆数据

GIS 模块进一步区分：

- `surface_class`
  - `Land`
  - `Sea`
  - `Unknown`
- `inland`
  - 在海岸缓冲区外的陆地区域

据此计算：

- `d_c`
  - 最近海岸 crossing 距离
- `d_lm`
  - 最长 inland 路径长度
- `d_tm`
  - 最长 land 路径长度

### 5.3 terrain shielding

terrain shielding 由 `PathMetricCalculator::calculate_terrain_shielding` 完成。实现流程如下：

1. 构建 terrain profile。
2. 基于有效地球半径 `effective_earth_radius_km` 计算曲率修正高度。
3. 对每个采样点计算视在仰角 `apparent_elevation_angle`。
4. 取最大仰角点作为地平线点。

输出包括：

- `terrain_shielded`
- `maximum_elevation_angle`
- `horizon_distance`
- `horizon_terrain_height_amsl`

## 6. 输入输出接口

### 6.1 参数定义

系统采用强类型结构体定义基础物理量：

- `FrequencyGHz`
- `DistanceKm`
- `HeightKm`
- `AngleDeg`
- `AngleRad`
- `LatitudeDeg`
- `LongitudeDeg`
- `AzimuthDeg`
- `TimePercentage`
- `Refractivity`
- `WaterVapourDensityGm3`
- `SpecificAttenuationDbPerKm`
- `LossDb`
- `GainDb`
- `RainRateMmPerHour`
- `Dimensionless`

### 6.2 单位说明

当前系统统一采用以下单位：

- 频率：`GHz`
- 距离：`km`
- 高度：`km`
- 角度：
  - 输入与大多数输出：`degrees`
  - 局部几何中间量：`radians`
- 时间百分比：`%`
- 折射度：N-units
- 水汽密度：`g/m^3`
- 比衰减：`dB/km`
- 损耗：`dB`
- 增益：`dB`
- 雨率：`mm/h`

### 6.3 输入格式

核心输入结构体如下：

- `PropagationMode1Input`
- `PropagationMode1LowBandInput`
- `PropagationMode1_60To105Input`
- `RainScatterMode2Input`
- `GreatCirclePathRequest`
- `CoordinationContourRequest`
- `P836Query`
- `P837Query`
- `P838Query`
- `P839Query`

说明：

- GIS 分析结果与传播模型之间通过结构体组合传递，不依赖全局状态。
- 路径、DEM 与海陆分类通过接口抽象注入，不写死外部数据源。

### 6.4 输出格式

核心输出结构体如下：

- `PropagationMode1Output`
- `PropagationMode1LowBandOutput`
- `PropagationMode1_60To105Output`
- `RainScatterMode2MainContourResult`
- `RainScatterMode2AuxiliaryContourResult`
- `GisPathAnalysisResult`
- `CoordinationContourResult`
- `RecommendationScalarValue`

其中协调区输出支持：

- `CoordinationContourPolygon`
- GeoJSON `FeatureCollection`

GeoJSON 输出特点如下：

- 坐标系：WGS84
- 几何类型：`Polygon`
- 支持跨反经线连续性处理
- 可直接导入 QGIS

## 7. 数值稳定性设计

### 7.1 极端情况处理

当前实现对极端输入进行了显式约束：

- `100 MHz ~ 790 MHz`
  - `f` 限制在 `0.1 GHz ~ 0.79 GHz`
  - `p1` 限制在 `1% ~ 50%`
- `790 MHz ~ 60 GHz`
  - `f` 限制在 `0.79 GHz ~ 60 GHz`
  - `p1` 限制在 `0.001% ~ 50%`
- `60 GHz ~ 105 GHz`
  - `f` 限制在 `60 GHz ~ 105 GHz`
  - `p` 限制在 `0.001% ~ 50%`
- mode (2)
  - `f` 限制在 `1 GHz ~ 40.5 GHz`
  - `p2` 限制在 `0.001% ~ 10%`
  - `dmin = 55 km`
  - 主迭代步长 `s = 1 km`

### 7.2 迭代终止条件

系统对每个模型均设置了确定性终止条件：

- 低频 mode (1)
  - `L2 >= L1` 或 `d_i >= dmax1`
- `790 MHz ~ 60 GHz` mode (1)
  - `L5 >= L3` 且 `L6 >= L4`
  - 否则 `d_i >= dmax1`
- `60 GHz ~ 105 GHz` mode (1)
  - `L9 >= target_loss`
  - 否则 `d_i >= target_distance_limit`
- mode (2)
  - `L_r < Lb_p2`
  - 否则退化至 `dmin`

上述机制保证迭代过程不存在无限循环。

### 7.3 浮点保护

当前工程已采用以下浮点保护措施：

- `log10(x)` 前使用正值钳位，避免 `log(0)`。
- 作为分母的距离、高度、角函数项使用最小正数保护。
- 反三角函数输入采用 `[-1, 1]` 区间钳位。
- 对极小角度的 `cot(epsilon)` 显式拒绝计算。
- 对非有限数值 `NaN` / `Inf` 进行输入校验。
- 对频率、时间百分比、雨率、地球半径等参数进行有效范围校验。

当前代码中，所有 dB 运算均显式通过 `LossDb` 或 `SpecificAttenuationDbPerKm` 表达，所有 `log` 运算均以 `log10` 实现。

## 8. 单元测试设计

### 8.1 测试框架

系统采用 GoogleTest，测试目录位于 `tests/`。当前测试项包括：

- `p620_propagation_mode_1_tests.cpp`
- `p620_propagation_mode_1_low_band_tests.cpp`
- `p620_propagation_mode_1_60_to_105_tests.cpp`
- `p620_rain_scatter_mode_2_tests.cpp`
- `p620_gis_path_analysis_tests.cpp`
- `p620_coordination_contour_tests.cpp`
- `p620_itu_recommendation_data_tests.cpp`

### 8.2 测试覆盖目标

测试覆盖以下维度：

- 正常工况
- 边界频率
- 边界时间百分比
- 极端距离
- 公式正确性
- 单位一致性
- 迭代终止条件
- GeoJSON 导出正确性
- 经纬度跨越与反经线连续性
- gridded data 查询与线程安全缓存

### 8.3 传播模型测试

传播模型测试包括：

- 低频 mode (1)
  - 公式 `(14)~(18)` 校核
  - inland / cold sea / warm sea
  - land/sea 混合插值
- `790 MHz ~ 60 GHz`
  - 公式 `(20)~(41)` 预计算与单步结果校核
  - `L3`、`L4`、`L5`、`L6` 区分验证
  - `1 km` 步长验证
  - 阈值终止与距离终止验证
- `60 GHz ~ 105 GHz`
  - 公式 `(43)~(49)` 校核
  - 主轮廓与辅助轮廓终止验证
- mode (2)
  - 公式 `(52)~(77)` 参考值校核
  - 主轮廓步长验证
  - 主轮廓与辅助轮廓终止逻辑验证

### 8.4 GIS 与系统级测试

GIS 与系统级测试包括：

- 大圆路径终点正确性
- `d_c`、`d_lm`、`d_tm` 区分正确性
- terrain shielding 检出能力
- `0°~359°` 轮廓生成完整性
- `max(mode1, mode2)` 组合规则
- polygon ring 闭合
- GeoJSON 内容完整性

## 9. 后续扩展方向

后续扩展建议如下：

- 接入真实 DEM 数据源与 GDAL 读取实现。
- 接入真实海陆矢量或栅格数据库。
- 接入 P.836/P.837/P.838/P.839 的 NetCDF/HDF5 gridded database。
- 为 `PropagationMode1Profile` 建立基于 GIS 分析结果的自动构造器。
- 建立统一的系统级协调距离求解入口，按频段自动分派传播模型。
- 增加数值稳定性负向测试：
  - `log(0)` 风险
  - 除零风险
  - 极小仰角
  - 极端 `d_i`
  - 非收敛边界
- 增加面向工程验收的基准算例库与回归测试集。
- 增加批量方位角并行计算与多线程调度能力。
- 在保持接口不变的前提下，引入更高阶插值方法与缓存淘汰策略。

## 附录 A：当前工程实现边界

当前版本的软件设计边界如下：

- 已实现 P.620 的核心传播公式段和协调区生成框架。
- 已实现 GIS 路径分析接口与测试替身，不依赖外部文件。
- 已实现 P.836/P.837/P.838/P.839 的统一接口框架，但未内置正式数据库内容。
- 当前说明书仅陈述已实现的软件结构与已在代码中存在的接口约束，不扩展未落地的理论流程。
