import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "scripts"))
from import_interactive_artifacts import usage_from_harbor_trial


class InteractiveUsageTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.agent = self.root / "agent"
        self.agent.mkdir()
        self.judgement = self.root / "verifier" / "judgement.json"

    def test_codex_deduplicates_cumulative_snapshots_and_checks_final_usage(self):
        (self.root / "result.json").write_text(json.dumps({
            "agent_result": {"n_output_tokens": 80, "n_input_tokens": 200, "n_cache_tokens": 150}
        }))
        (self.agent / "codex.txt").touch()
        session = self.agent / "sessions" / "rollout-example.jsonl"
        session.parent.mkdir()
        events = [json.dumps({"payload": {"type": "token_count", "info": {
            "total_token_usage": {"output_tokens": n, "reasoning_output_tokens": 10}
        }}}) for n in [20, 20, 80]]
        session.write_text("\n".join(events))
        self.assertEqual(usage_from_harbor_trial(self.judgement), {
            "rounds": 2, "outputTokens": 80, "inputTokens": 200, "cachedInputTokens": 150
        })
        session.write_text(events[0])
        self.assertNotIn("rounds", usage_from_harbor_trial(self.judgement))

    def test_deepseek_reads_final_usage_even_with_null_harbor_counters(self):
        (self.root / "result.json").write_text('{"agent_result": {"n_output_tokens": null}}')
        (self.agent / "deepseek-harness-live.json").write_text('{"rounds": 3}')
        projection = self.agent / "deepseek-harness-usage.json"
        usage = {"last": {"turn": 1, "step": 5}, "totals": {
            "uncachedInputTokens": 10, "cacheReadTokens": 80, "cacheWriteTokens": 3, "outputTokens": 45
        }}
        projection.write_text(json.dumps({"record": {"rows": {"tokenUsage": {"val": usage}}}}))
        self.assertEqual(usage_from_harbor_trial(self.judgement), {
            "rounds": 5, "inputTokens": 93, "cachedInputTokens": 80, "outputTokens": 45
        })
