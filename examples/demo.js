// 示例 JavaScript 脚本（网易《我的世界》中国版 3.10.20 Android 客户端）
// 复制到 <base>/JavaScript/ 后调用 nativeRun("javascript", "demo.js")。

var ready = ScriptHost.offsetsReady();
console.log("offsetsReady = " + ready + " version = " + ScriptHost.version());

if (ready) {
    var p = ScriptHost.pos();
    console.log("pos = " + (p.has ? (Math.round(p.x) + ", " + Math.round(p.y) + ", " + Math.round(p.z)) : "无"));
    ScriptHost.toast("JS 加载器已运行");

    // 附近实体：[{ name, dist }, ...]，filter 由宿主定义。
    var list = ScriptHost.nearby(5, "entity");
    var best = -1, bestDist = 1e9;
    for (var i = 0; i < list.length; i++) {
        if (list[i].dist >= 0 && list[i].dist < bestDist) {
            bestDist = list[i].dist;
            best = i;
        }
    }
    if (best >= 0) {
        ScriptHost.attack(list[best].name);
        ScriptHost.swing();
    }
} else {
    ScriptHost.toast("偏移表尚未就绪");
}
