"use strict";

// Display only. Remove a key to restore its results without rebuilding scores.
const hiddenModelKeys = new Set([
  "claude-sonnet-5-5",
  "qwen3.8-27b",
  "nvidia-nemotron-3-ultra-550b-a55b",
  "gpt-oss-120b",
  "glm-5-3-flash",
  "gpt-6-1-terra",
]);

function isModelVisible(entry) {
  return !hiddenModelKeys.has(entry.modelKey);
}
