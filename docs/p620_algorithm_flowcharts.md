# ITU-R P.620 系统算法流程图

## 1. 说明

本文档给出当前 P.620 协调区预测软件的算法流程图，采用 `Mermaid` 与 `Markdown` 表达。

覆盖范围包括：

- 主流程
- propagation mode (1)
- propagation mode (2)
- iterative solver
- contour generation
- GIS sampling

说明：

- 流程图基于当前工程的实际实现组织。
- 所有流程均按模块化工程实现表达，不采用过度抽象的教学式简化结构。

## 2. 系统主流程

```mermaid
flowchart TD
    A[输入工程参数<br/>地球站坐标 / 分析距离 / 传播参数 / 轮廓请求] --> B[构造 GIS 分析请求<br/>GreatCirclePathRequest + GisPathAnalysisOptions]
    B --> C[GIS 路径分析<br/>GisPathAnalyzer::analyze]
    C --> C1[大圆路径采样<br/>GreatCircleSampler]
    C1 --> C2[地形剖面构建<br/>TerrainProfileBuilder]
    C2 --> C3[路径指标计算<br/>d_c / d_lm / d_tm / terrain shielding]
    C3 --> D[形成传播模型输入]
    D --> E{频率范围判定}
    E -->|100 MHz ~ 790 MHz| F[mode (1) 低频段求解<br/>PropagationMode1LowBandIterativeSolver]
    E -->|790 MHz ~ 60 GHz| G[mode (1) 中频段求解<br/>PropagationMode1IterativeSolver]
    E -->|60 GHz ~ 105 GHz| H[mode (1) 高频段求解<br/>PropagationMode1_60To105IterativeSolver]
    D --> I{是否需要 mode (2)<br/>频率 1 GHz ~ 40.5 GHz}
    I -->|是| J[mode (2) 主轮廓求解<br/>RainScatterMode2IterativeSolver]
    I -->|否| K[仅保留 mode (1) 结果]
    F --> L[形成当前方位角 mode (1) 协调距离]
    G --> L
    H --> L
    J --> M[形成当前方位角 mode (2) 协调距离]
    K --> N[进入轮廓组合]
    L --> N
    M --> N
    N[系统组合规则<br/>d_coordination = max(d_mode_1, d_mode_2)] --> O{是否为单一方位角分析}
    O -->|是| P[输出单方向分析结果]
    O -->|否| Q[0°~359° 全方位扫描]
    Q --> R[协调区轮廓生成<br/>CoordinationContourGenerator]
    R --> S[polygon 构建<br/>CoordinationPolygonBuilder]
    S --> T[GeoJSON 导出<br/>CoordinationGeoJsonExporter]
    T --> U[输出协调区结果]
```

## 3. GIS 路径采样与路径分析流程

```mermaid
flowchart TD
    A[输入 GreatCirclePathRequest<br/>earth_station / azimuth / path_distance] --> B[校验输入坐标与路径长度]
    B --> C[输入采样步长 sample_step]
    C --> D[GreatCircleSampler::sample]
    D --> D1[按路径长度计算整步采样点]
    D1 --> D2[逐点进行大圆定位计算]
    D2 --> D3[若末端未整除则补终点样本]
    D3 --> E[输出 GreatCirclePathSample 序列]
    E --> F[TerrainProfileBuilder::build]
    F --> F1[调用 ElevationProvider 获取 terrain_height_amsl]
    F1 --> F2[调用 SurfaceClassifier 获取 surface_class]
    F2 --> F3[识别 coastline crossings]
    F3 --> F4[基于 coastal_buffer_km 判定 inland]
    F4 --> F5[构建 PathSection 序列]
    F5 --> F6[基于 effective_earth_radius_km 计算 curvature_adjusted_height]
    F6 --> F7[计算 apparent_elevation_angle]
    F7 --> G[输出 TerrainProfile]
    G --> H[PathMetricCalculator]
    H --> H1[计算 d_c]
    H --> H2[计算 d_c_status]
    H --> H3[计算 d_lm]
    H --> H4[计算 d_tm]
    H --> H5[计算 terrain shielding]
    H1 --> I[组装 GisPathAnalysisResult]
    H2 --> I
    H3 --> I
    H4 --> I
    H5 --> I
    I --> J[输出 GIS 分析结果]
```

## 4. propagation mode (1) 总体流程

```mermaid
flowchart TD
    A[输入传播参数与 GIS 路径参数] --> B{频率判定}
    B -->|0.1 GHz ~ 0.79 GHz| C[低频段 mode (1)<br/>Attachment 2 Section 2]
    B -->|0.79 GHz ~ 60 GHz| D[中频段 mode (1)<br/>Attachment 2 Section 3]
    B -->|60 GHz ~ 105 GHz| E[高频段 mode (1)<br/>Attachment 2 Section 4]
    C --> F[输出低频段协调距离 d1]
    D --> G[输出中频段协调距离 d1<br/>并保留 L3/L4/L5/L6]
    E --> H[输出高频段协调距离 d1 或 dq]
```

## 5. propagation mode (1) 低频段流程

```mermaid
flowchart TD
    A[输入 PropagationMode1LowBandInput] --> B[校验 f / p1 / dmin / dmax1 / s / profile]
    B --> C[计算 L1<br/>公式 14]
    C --> D[i = 0]
    D --> E[计算 d_i = dmin + i*s<br/>公式 15]
    E --> F[从 PathProfile 获取路径状态<br/>all_inland / all_sea / mixed_land_sea / d_tm / effective_sea_classification]
    F --> G[计算 L_bl<br/>公式 16]
    G --> H{路径类型}
    H -->|all_inland| I[L2 = L_bl]
    H -->|all_sea| J[计算 L_bs<br/>公式 17a 或 17b]
    J --> K[L2 = L_bs]
    H -->|mixed_land_sea| L[计算 L_bs<br/>公式 17a 或 17b]
    L --> M[计算 land/sea 插值 L2<br/>公式 18]
    I --> N{L2 >= L1 ?}
    K --> N
    M --> N
    N -->|是| O[输出 d1 = d_i]
    N -->|否| P{d_i >= dmax1 ?}
    P -->|是| Q[输出 d1 = d_i<br/>reached_dmax1 = true]
    P -->|否| R[i = i + 1]
    R --> E
```

## 6. propagation mode (1) 中频段流程

```mermaid
flowchart TD
    A[输入 PropagationMode1Input] --> B[校验 f / p1 / dmin / dmax1 / theta_h / N0 / beta_p / zeta_r / d_c / rho_0 / rho_dmin / profile]
    B --> C[预计算阶段<br/>PropagationMode1Model::precompute]
    C --> C1[计算 gamma_o<br/>公式 20a/20b]
    C1 --> C2[计算 gamma_wt 与 A_w<br/>公式 22a/22b]
    C2 --> C3[计算 gamma_d<br/>公式 23]
    C3 --> C4[计算 A_c<br/>公式 24]
    C4 --> C5[计算 A1 与 L3<br/>公式 25/26]
    C5 --> C6[计算 epsilonL 与 L_f<br/>公式 27/28]
    C6 --> C7[计算 A2 与 L4<br/>公式 29/30]
    C7 --> D[进入迭代]
    D --> E[i = 0, sum_gamma_w = 0]
    E --> F[计算 d_i = dmin + i<br/>公式 31]
    F --> G[从 PropagationMode1Profile 获取<br/>rho_i / d_lm / d_tm]
    G --> H[计算 gamma_w(rho_i)<br/>公式 21]
    H --> I[更新 sum_gamma_w]
    I --> J[计算 A_g<br/>公式 32]
    J --> K[计算 tau<br/>公式 33]
    K --> L[计算 mu1<br/>公式 34]
    L --> M[计算 sigma 与 mu2<br/>公式 35/36]
    M --> N[计算 mu4<br/>公式 37a/37b]
    N --> O[计算 beta<br/>公式 38]
    O --> P[计算 Gamma<br/>公式 39]
    P --> Q[计算 L5<br/>公式 40]
    Q --> R[计算 L6<br/>公式 41]
    R --> S{L5 >= L3 且 L6 >= L4 ?}
    S -->|是| T[输出 d1 = d_i<br/>并保留 L3/L4/L5/L6]
    S -->|否| U{d_i >= dmax1 ?}
    U -->|是| V[输出 d1 = d_i<br/>reached_dmax1 = true]
    U -->|否| W[i = i + 1]
    W --> F
```

## 7. propagation mode (1) 高频段流程

```mermaid
flowchart TD
    A[输入 PropagationMode1_60To105Input] --> B[校验 f / p / dmin / dmax1 / s=1km / A_h / Lb_p / Lbq_p]
    B --> C[吸收计算阶段<br/>PropagationMode1_60To105AbsorptionCalculator]
    C --> C1[计算 gamma_om<br/>公式 43a/43b]
    C1 --> C2[计算 gamma_wm<br/>公式 44]
    C2 --> C3[计算 gamma_gm<br/>公式 45]
    C3 --> D[预计算阶段<br/>PropagationMode1_60To105Model::precompute]
    D --> D1[计算 L7<br/>公式 46]
    D1 --> D2[计算 L8 / L8q<br/>公式 47a/47b]
    D2 --> D3{contour_type}
    D3 -->|MainOrSupplementary| E[target_loss = L8<br/>target_distance_limit = dmax1]
    D3 -->|Auxiliary| F[target_loss = L8q<br/>target_distance_limit = d1]
    E --> G[进入迭代]
    F --> G
    G --> H[i = 0]
    H --> I[计算 d_i = dmin + i*s<br/>公式 48]
    I --> J[计算 L9<br/>公式 49]
    J --> K{L9 >= target_loss ?}
    K -->|是| L[输出 d1 或 dq]
    K -->|否| M{d_i >= target_distance_limit ?}
    M -->|是| N[输出 d1 或 dq<br/>reached_distance_limit = true]
    M -->|否| O[i = i + 1]
    O --> I
```

## 8. propagation mode (2) 主轮廓流程

```mermaid
flowchart TD
    A[输入 RainScatterMode2Input] --> B[校验 f / p2 / dmin=55km / s=1km / dmax2 / R_p2 / gamma_R / h_R / rho / epsilon / epsilon_s / G_T / Lb_p2 / r_E]
    B --> C[i = 0]
    C --> D[计算 r_i = dmax2 - i*s]
    D --> E{r_i < dmin ?}
    E -->|是| F[退化为 d_r = dmin<br/>并输出 d_e / L_r]
    E -->|否| G[RainScatterMode2Model::evaluate_terms]
    G --> G1[计算 d_c<br/>公式 52]
    G1 --> G2[计算 eta 与 r_m<br/>公式 53/54]
    G2 --> G3[计算 gamma_o / gamma_wv<br/>公式 55/56]
    G3 --> G4[计算 delta / h_m / r_t / r_r / d_e<br/>公式 60/62/63/64]
    G4 --> G5[计算 h_c<br/>公式 65]
    G5 --> G6[计算 Gamma_2 / Gamma_1<br/>公式 66/67]
    G6 --> G7[计算 Gamma_b / Gamma_a<br/>公式 68/69]
    G7 --> G8[计算 C_b / C_a / C<br/>公式 70/71/72]
    G8 --> G9[计算 S 与 ten_log_S<br/>公式 73]
    G9 --> G10[计算 d_to / d_tv<br/>公式 74a/74b]
    G10 --> G11[计算 d_ro / d_rv<br/>公式 75a/75b]
    G11 --> G12[计算 A_g<br/>公式 76]
    G12 --> G13[计算 L_r<br/>公式 77]
    G13 --> H{L_r < Lb_p2 ?}
    H -->|是| I[输出 d_r = 当前或上一步 r_i<br/>terminated_by_L_r = true]
    H -->|否| J[保存当前迭代结果]
    J --> K[i = i + 1]
    K --> D
```

## 9. propagation mode (2) 辅助轮廓流程

```mermaid
flowchart TD
    A[输入 RainScatterMode2Input + MainContourResult + phi + omega_step] --> B[校验 antenna_pattern 非空<br/>校验 omega_step > 0]
    B --> C[计算 b = 2 * d_e(main contour)]
    C --> D[按 omega_step 遍历 omega]
    D --> E[初始化 r_b = d_r(main contour)]
    E --> F[计算 psi_1 / psi_2 / psi<br/>公式 78/79/80]
    F --> G{psi > phi ?}
    G -->|是| H[该点与主轮廓重合]
    G -->|否| I[按 0.2 km 反向递减 r_b]
    I --> J[重新计算 psi_1 / psi_2 / psi]
    J --> K[计算候选 d]
    K --> L{d < dmin ?}
    L -->|是| M[该点退化到 dmin]
    L -->|否| N[计算 nu = phi - psi]
    N --> O[由 antenna_pattern 计算 G_nu]
    O --> P[计算 L_r]
    P --> Q{L_r < Lb_p2 ?}
    Q -->|是| R[回退 0.2 km 并固定结果]
    Q -->|否| S[继续递减 r_b]
    S --> I
    H --> T[计算最终 d / theta_d / G_nu / L_r]
    M --> T
    R --> T
    T --> U[写入 AuxiliaryContourPoint]
    U --> V{是否还有下一个 omega ?}
    V -->|是| D
    V -->|否| W[输出 AuxiliaryContourResult]
```

## 10. 迭代求解器通用工程流程

```mermaid
flowchart TD
    A[输入参数结构体] --> B[统一输入校验]
    B --> C[初始化预计算数据]
    C --> D[初始化迭代索引与累积量]
    D --> E[执行单步迭代计算]
    E --> F[记录中间结果到 iterations]
    F --> G{达到物理判据门限?}
    G -->|是| H[输出协调距离与最终损耗]
    G -->|否| I{达到工程距离上限?}
    I -->|是| J[输出距离上限处结果<br/>并标记终止原因]
    I -->|否| K[更新索引/累积量]
    K --> E
```

## 11. 协调区轮廓生成流程

```mermaid
flowchart TD
    A[输入 CoordinationContourRequest] --> B[校验地球站坐标与 analysis_distance]
    B --> C[azimuth = 0]
    C --> D[构造当前方位角 GreatCirclePathRequest]
    D --> E[执行 GIS 路径分析]
    E --> F[构造 CoordinationDistanceContext]
    F --> G[求解 d_mode_1]
    G --> H[求解 d_mode_2]
    H --> I[计算 d_coordination = max(d_mode_1, d_mode_2)]
    I --> J[计算 boundary_point]
    J --> K[计算 unwrapped_longitude]
    K --> L[记录 CoordinationContourSample]
    L --> M{azimuth < 359 ?}
    M -->|是| N[azimuth = azimuth + 1]
    N --> D
    M -->|否| O[CoordinationPolygonBuilder::build]
    O --> O1[遍历 360 个样点构建 exterior_ring]
    O1 --> O2[闭合 polygon ring]
    O2 --> O3[判断是否 crosses_antimeridian]
    O3 --> P[输出 CoordinationContourResult]
```

## 12. GeoJSON 导出流程

```mermaid
flowchart TD
    A[输入 CoordinationContourResult] --> B[校验 samples 非空]
    B --> C[校验 polygon.exterior_ring 非空]
    C --> D[写入 FeatureCollection 头]
    D --> E[写入 Feature 属性]
    E --> F[写入 WGS84 标识与地球站元数据]
    F --> G[写入 Polygon geometry]
    G --> H[遍历 exterior_ring 坐标]
    H --> I[按 longitude, latitude 顺序格式化输出]
    I --> J[闭合 JSON 结构]
    J --> K[输出 GeoJSON 字符串]
```
