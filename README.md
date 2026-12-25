# maa-mahjong-cpp

基于 MaaFramework 思路的 C++ 麻将自动化测试项目。MaaFramework 负责设备、截图、输入和任务执行，麻将规则、视觉状态转换和策略放在本项目中。

## 当前状态

- C++20 + CMake 工程骨架
- 手牌解析和固定数组牌表示
- 标准型、七对子、国士无双向听数
- 基础弃牌推荐
- ROI 灰度模板匹配
- 平台截图与输入接口
- MAA 风格任务图节点
- 可执行任务运行器，支持识别回调、重试、点击和节点跳转
- 模板匹配结果可转换为牌和手牌状态
- 回合控制器可串联截图、识别、弃牌推荐和点击
- 预留 MaaFramework feature

## 构建

```powershell
cmake --preset windows-vs2022
cmake --build --preset windows-release
ctest --preset windows-release-tests
```

项目已在 Windows Visual Studio 2022 MSVC 19.44 上完成 Release 编译和测试验证。

## 设计原则

- 参考 MAA 的识别节点和任务编排能力
- 复用 MaaFramework 的控制器能力，不复制明日方舟资源
- Android、Windows 和 Web 使用统一平台接口
- 实时状态来自截图识别，游戏策略不读取网页业务 JSON
- 多模板识别提供候选排序和重叠抑制，后续可接入 GPU 推理后端

## 持续集成

`.github/workflows/ci.yml` 会在推送到 `main` 或提交 Pull Request 时自动执行 Windows MSVC 和 Linux GCC 编译测试。

算法参考清单见 [docs/ALGORITHM_REFERENCES.md](docs/ALGORITHM_REFERENCES.md)。
