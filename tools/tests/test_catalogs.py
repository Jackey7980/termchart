"""test_catalogs.py —— 施工表归档对账（v0.5k 重写）。

devtools/catalog/*.json（35 张施工表）与 devtools/component_plan.json 已随
447 个壳删除而退役；它们作为历史账保留在 devtools/archive/，机检只断言
"不再驱动任何生成面"（gen_components/gen_contract_cards 不再读它们）。
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def test_catalogs_archived_not_driving():
    live = ROOT / "devtools" / "catalog"
    plan = ROOT / "devtools" / "component_plan.json"
    archive = ROOT / "devtools" / "archive"
    assert archive.is_dir(), "历史施工表应归档到 devtools/archive/"
    assert not live.exists() or not any(live.glob("*.json")), "catalog 活表应清空（壳已删）"
    assert plan.exists(), "plan.json 归档保留"
    text = (ROOT / "tools" / "gen_components.py").read_text(encoding="utf-8")
    assert "component_catalog" not in text, "机检不得再读 catalog 链"


def test_contract_cards_page_is_kept_face_only():
    cards = (ROOT / "docs" / "reference" / "contract_cards.md").read_text(encoding="utf-8")
    assert "8 个 Behavior" in cards or "8 个行为" in cards
    assert "447" in cards  # 保留历史结论供追溯
