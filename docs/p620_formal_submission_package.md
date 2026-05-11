# ITU-R P.620 协调区预测软件正式提交材料

## 1. 文档性质

本文档作为当前 ITU-R P.620 协调区预测软件的正式提交材料总说明，用于：

- 科研项目验收
- 工程实现评审
- 软件维护移交
- 后续扩展开发的基线文档引用

本文档内容基于当前仓库内实际实现、可编译代码、可执行测试和已形成的工程文档整理，不对未实现功能做推测性表述。

## 2. 项目名称与目标

### 2.1 项目名称

`100 MHz 至 105 GHz 地球站周围协调区预测软件`

### 2.2 项目目标

本项目面向地球站周围协调区预测任务，建立符合 ITU-R Recommendation 的工程级传播计算框架，实现以下能力：

- 按 ITU-R P.620 Recommendation 计算协调距离
- 支持 `100 MHz ~ 105 GHz` 频段内不同传播模式分段建模
- 支持 `0°~359°` 全方位协调区轮廓计算
- 支持大圆路径 GIS 采样、海陆分类及 terrain shielding 分析
- 支持导出 WGS84 GeoJSON 结果，供 GIS 平台直接使用
- 为 P.836、P.837、P.838、P.839 gridded data 接入预留统一接口

### 2.3 工程定位

本项目定位为科研级、工程级可维护软件实现，强调：

- 公式来源可追溯
- 计算边界可验证
- 数值行为可解释
- 模块职责清晰
- 测试结果可复现

## 3. 实现依据

### 3.1 主要建议书

本项目以 `Recommendation ITU-R P.620-7` 为核心实现依据。

### 3.2 已实现公式范围

#### 3.2.1 propagation mode (1)

- Attachment 2 Section 2
  - `100 MHz ~ 790 MHz`
  - 公式 `(14)~(18)`
- Attachment 2 Section 3
  - `790 MHz ~ 60 GHz`
  - 公式 `(20)~(41)`
- Attachment 2 Section 4
  - `60 GHz ~ 105 GHz`
  - 公式 `(43)~(49)`

#### 3.2.2 propagation mode (2)

- Attachment 3
  - hydrometeor scatter
  - 主计算公式 `(50)~(77)` 对当前已实现部分进行了工程落地
  - 辅助轮廓几何公式 `(78)~(82)`

### 3.3 相关接口预留

为后续接入环境统计参数数据库，项目已提供统一接口架构，覆盖：

- `P.836`
- `P.837`
- `P.838`
- `P.839`

当前该部分为接口、插值与缓存架构实现，不内置正式外部数据库内容。

## 4. 适用范围与频段

### 4.1 总体适用频段

系统总体目标频段为：

```text
100 MHz ~ 105 GHz
```

统一换算后，工程内部频率输入单位为：

```text
GHz
```

即：

- `100 MHz = 0.1 GHz`
- `105 GHz = 105 GHz`

### 4.2 分模型适用范围

| 模型 | 频段 | 标准来源 |
| --- | --- | --- |
| propagation mode (1) low band | `0.1 GHz ~ 0.79 GHz` | Attachment 2 Section 2 |
| propagation mode (1) middle band | `0.79 GHz ~ 60 GHz` | Attachment 2 Section 3 |
| propagation mode (1) high band | `60 GHz ~ 105 GHz` | Attachment 2 Section 4 |
| propagation mode (2) hydrometeor scatter | `1 GHz ~ 40.5 GHz` | Attachment 3 |

说明：

- 各模型输入范围在代码中具有显式校验
- 对超范围输入，系统通过异常机制拒绝计算

## 5. 系统实现概况

### 5.1 源码模块

当前工程源代码模块如下：

| 模块 | 文件 | 功能 |
| --- | --- | --- |
| 通用强类型 | `src/p620_common_types.h` | 统一物理量类型与单位约束 |
| low-band mode (1) | `src/p620_propagation_mode_1_low_band.*` | `100 MHz ~ 790 MHz` 模型 |
| middle-band mode (1) | `src/p620_propagation_mode_1.*` | `790 MHz ~ 60 GHz` 模型 |
| high-band mode (1) | `src/p620_propagation_mode_1_60_to_105.*` | `60 GHz ~ 105 GHz` 模型 |
| mode (2) | `src/p620_rain_scatter_mode_2.*` | 雨散射主轮廓与辅助轮廓 |
| GIS | `src/p620_gis_path_analysis.*` | 路径采样、海陆分类、terrain shielding |
| contour | `src/p620_coordination_contour.*` | 全方位协调区轮廓生成与 GeoJSON 导出 |
| ITU-R data interface | `src/p620_itu_recommendation_data.*` | P.836/P.837/P.838/P.839 统一接口 |

### 5.2 设计原则

项目采用以下工程原则：

- 强类型结构体表达物理量
- 传播模型、GIS、轮廓生成、数据接口解耦
- 公式分段实现，避免跨频段混用
- 迭代求解器与单步模型分离
- GeoJSON 导出与数值核心算法分离
- 输入校验与数值保护前置

### 5.3 维护性设计

为支持长期维护，当前实现具备以下特征：

- 所有关键输入结构独立定义
- 关键中间量显式保留在输出结构中
- mode (1) 中 `L3`、`L4`、`L5`、`L6` 明确区分
- `log10` 运算单独封装
- GIS provider 与 gridded data provider 采用接口注入
- 单元测试覆盖核心求解、边界输入和导出格式

## 6. 参数体系与单位约束

### 6.1 统一单位

本项目统一采用以下工程单位：

| 量纲 | 单位 |
| --- | --- |
| 频率 | `GHz` |
| 距离 | `km` |
| 高度 | `km` |
| 损耗 | `dB` |
| 比衰减 | `dB/km` |
| 角度 | `degree` |
| 弧度 | `radian` |
| 时间百分比 | `%` |
| 雨率 | `mm/h` |
| 水汽密度 | `g/m^3` |

### 6.2 强类型封装

当前系统中已使用的强类型包括：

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

### 6.3 参数命名要求

系统实现遵循以下参数命名原则：

- 变量名优先与 P.620 参数保持一致
- 中间量不使用模糊缩写替代标准记号
- 模型内部参数与外部 GIS 参数显式区分
- dB 量与线性量不混用命名

## 7. 公式来源与实现约束

### 7.1 公式来源约束

当前工程对已实现传播模型采用以下约束：

- 公式来自 ITU-R P.620-7 指定章节
- 代码注释中标注公式编号
- 未明确实现的标准项不以猜测方式补写
- 如标准项后续需扩展而当前不明确，应采用 `TODO` 标记

### 7.2 主要公式来源索引

| 主题 | 标准来源 |
| --- | --- |
| low-band propagation mode (1) | Attachment 2 Section 2, 公式 `(14)~(18)` |
| middle-band propagation mode (1) | Attachment 2 Section 3, 公式 `(20)~(41)` |
| gaseous absorption in high band | Attachment 2 Section 4, 公式 `(43)~(45)` |
| high-band propagation loss | Attachment 2 Section 4, 公式 `(46)~(49)` |
| rain scatter main contour | Attachment 3, 公式 `(52)~(77)` 已实现部分 |
| auxiliary contour geometry | Attachment 3, 公式 `(78)~(82)` |

### 7.3 公式文档附件

完整公式整理文档见：

- [p620_core_formulas.md](C:/Users/Peeta/Desktop/evaluation%20of%20coordination%20distances/docs/p620_core_formulas.md)

该附件包含：

- 公式编号
- 变量定义
- 单位
- 迭代停止条件
- contour 组合关系

## 8. 核心计算能力说明

### 8.1 propagation mode (1)

#### 8.1.1 `100 MHz ~ 790 MHz`

实现内容包括：

- inland
- cold sea
- warm sea
- land/sea 插值
- 协调距离迭代求解

迭代条件基于：

- `L2 >= L1`
- 或达到 `dmax1`

#### 8.1.2 `790 MHz ~ 60 GHz`

实现内容包括：

- 气体吸收相关量计算
- `L3`
- `L4`
- `L5`
- `L6`
- 1 km 固定步长迭代
- 协调距离求解

终止条件为：

- `L5 >= L3`
- 且 `L6 >= L4`
- 否则达到 `dmax1`

#### 8.1.3 `60 GHz ~ 105 GHz`

实现内容包括：

- 大气吸收
- 主轮廓与辅助轮廓阈值
- `L9` 迭代求解
- 1 km 固定步长

### 8.2 propagation mode (2)

实现内容包括：

- 雨散射主轮廓求解
- 辅助轮廓几何计算
- 不同方位角支持
- 天线方向图接口
- 1 km 固定步长反向迭代

### 8.3 GIS 分析

实现内容包括：

- 大圆路径采样
- 海陆分类
- `d_c`
- `d_lm`
- `d_tm`
- terrain shielding

### 8.4 协调区轮廓生成

实现内容包括：

- `0°~359°` 全方位样点
- `max(mode1, mode2)` 组合规则
- polygon 构建
- 反经线连续性处理
- GeoJSON 导出

## 9. 数值稳定性与工程可靠性

### 9.1 设计原则

本项目在数值实现上优先考虑工程可靠性，不以“理论可写出公式”为充分条件，而以“可稳定运行、可校验、可边界控制”为实现标准。

### 9.2 已采用保护措施

当前工程已显式采用以下数值保护：

- `log10(x)` 前执行最小正值钳位
- 分母量执行正值约束
- 三角函数反函数输入钳位到 `[-1, 1]`
- 频率、时间百分比、距离、步长和角度执行范围校验
- 非有限数 `NaN / Inf` 直接拒绝
- 迭代求解均设置确定性停止边界
- mode (1) 与 mode (2) 的距离搜索均有限长

### 9.3 迭代可靠性

当前实现避免无界迭代，原因如下：

- low-band mode (1) 在 `L2 >= L1` 或 `dmax1` 时终止
- middle-band mode (1) 在 `L5/L6` 满足门限或 `dmax1` 时终止
- high-band mode (1) 在达到目标损耗或距离上限时终止
- mode (2) 在主轮廓从 `dmax2` 反向迭代到 `dmin` 时强制终止

### 9.4 可靠性约束说明

系统当前在工程实现上具有以下可靠性边界：

- 不依赖外部网络
- 单元测试不依赖外部数据文件
- GIS 通过接口注入实现，不写死数据源
- gridded data 通过 provider 体系扩展，不与传播核心耦合

## 10. 测试与验证结论

### 10.1 测试框架

项目使用 `GoogleTest` 进行单元测试与回归验证。

当前测试文件包括：

- `tests/p620_propagation_mode_1_low_band_tests.cpp`
- `tests/p620_propagation_mode_1_tests.cpp`
- `tests/p620_propagation_mode_1_60_to_105_tests.cpp`
- `tests/p620_rain_scatter_mode_2_tests.cpp`
- `tests/p620_gis_path_analysis_tests.cpp`
- `tests/p620_coordination_contour_tests.cpp`
- `tests/p620_itu_recommendation_data_tests.cpp`

### 10.2 实际测试执行结果

已在当前工程构建目录执行：

```text
ctest --test-dir build_mingw --output-on-failure
```

实际结果：

- 测试程序数：`7`
- 通过数：`7`
- 失败数：`0`
- 总体结论：`100% tests passed`

### 10.3 测试覆盖范围

当前测试覆盖：

- 正常工况
- 边界频率
- 边界时间百分比
- 极端距离
- 迭代终止条件
- GeoJSON 输出
- GIS 路径分析
- 非法参数拒绝

### 10.4 物理合理性要求

当前测试数据遵循以下原则：

- 频率取值位于各模型适用范围内
- 距离与站点参数保持工程可解释性
- 高值雨率、低时间百分比等极端场景用于验证边界稳定性
- 高频段结果体现大气吸收增强趋势
- 雨散射结果体现雨率、气体吸收与所需损耗之间的耦合关系

### 10.5 测试文档附件

正式测试报告见：

- [p620_test_report.md](C:/Users/Peeta/Desktop/evaluation%20of%20coordination%20distances/docs/p620_test_report.md)

## 11. 输入输出接口材料

### 11.1 输入输出接口说明

系统已形成正式接口说明文档，覆盖：

- 输入参数定义
- 类型
- 单位
- 范围
- 是否必选
- 输出结构定义
- GeoJSON 格式
- 错误处理

详见：

- [p620_input_output_interface_specification.md](C:/Users/Peeta/Desktop/evaluation%20of%20coordination%20distances/docs/p620_input_output_interface_specification.md)

### 11.2 示例调用材料

当前仓库提供可编译 API 使用示例：

- [p620_api_usage_example.cpp](C:/Users/Peeta/Desktop/evaluation%20of%20coordination%20distances/examples/p620_api_usage_example.cpp)

该示例展示：

- 初始化
- 输入参数组织
- GIS 分析
- 单路径 mode (1) / mode (2) 计算
- 协调区轮廓生成
- GeoJSON 导出

## 12. 工程文档附件索引

当前正式文档附件如下：

| 文档 | 作用 |
| --- | --- |
| [p620_software_design_specification.md](C:/Users/Peeta/Desktop/evaluation%20of%20coordination%20distances/docs/p620_software_design_specification.md) | 软件设计说明书 |
| [p620_input_output_interface_specification.md](C:/Users/Peeta/Desktop/evaluation%20of%20distances/docs/p620_input_output_interface_specification.md) | 输入输出接口说明书 |
| [p620_core_formulas.md](C:/Users/Peeta/Desktop/evaluation%20of%20coordination%20distances/docs/p620_core_formulas.md) | 核心公式整理 |
| [p620_test_report.md](C:/Users/Peeta/Desktop/evaluation%20of%20coordination%20distances/docs/p620_test_report.md) | 测试报告 |
| [p620_algorithm_flowcharts.md](C:/Users/Peeta/Desktop/evaluation%20of%20coordination%20distances/docs/p620_algorithm_flowcharts.md) | 算法流程图文档 |
| [p620_command_line_help.md](C:/Users/Peeta/Desktop/evaluation%20of%20coordination%20distances/docs/p620_command_line_help.md) | 命令行帮助文档 |

## 13. 当前工程边界说明

为保证提交材料与实际实现一致，现对当前工程边界作如下说明：

- 已实现 P.620 核心传播模型分段求解框架
- 已实现 GIS 抽象分析、轮廓生成与 GeoJSON 导出
- 已实现 P.836/P.837/P.838/P.839 统一接口架构
- 当前未内置真实 DEM、海岸线、NetCDF/HDF5 生产数据库
- 当前未提供统一生产级 CLI 工具，仅提供 API 示例和命令行帮助规范文档

上述边界不影响当前项目作为科研级传播算法工程实现、软件设计评审对象和后续扩展基线的提交属性。

## 14. 综合结论

当前 ITU-R P.620 协调区预测软件已形成一套可编译、可测试、可维护、可扩展的工程实现，具备以下提交条件：

- 传播模型分段实现明确
- 公式来源可追溯
- 输入输出单位统一
- 数值稳定性设计明确
- 测试结果已复核通过
- 工程文档体系完整

基于当前实现状态，本项目可作为：

- 科研验收材料
- 工程原型交付材料
- 后续生产系统集成基线
- 传播算法维护与扩展依据

## 15. 提交建议

建议以以下清单作为正式提交包：

1. 源代码目录 `src/`
2. 单元测试目录 `tests/`
3. 示例目录 `examples/`
4. 主构建文件 `CMakeLists.txt`
5. 本文档 `p620_formal_submission_package.md`
6. 设计说明书
7. 输入输出接口说明书
8. 核心公式整理文档
9. 测试报告
10. 算法流程图文档

如需形成对外提交压缩包，建议将 `docs/` 目录作为正式文档附件目录统一归档。
