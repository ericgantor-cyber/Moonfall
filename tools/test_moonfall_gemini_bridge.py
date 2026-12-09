"""Offline contract tests: no Google key or network access required."""
import io
import json
import unittest
from moonfall_gemini_bridge import translate, extract_reply, generate, SYSTEM_PREFIX

def request(*history):
    return {"stream": False, "messages": [
        {"role": "system", "content": SYSTEM_PREFIX + " Name: Nyra."},
        *history, {"role": "user", "content": "Tell me a story."}]}

def response(text="Welcome, traveler.", finish="STOP"):
    return {"candidates": [{"finishReason": finish, "content": {
        "parts": [{"text": "hidden", "thought": True}, {"text": text}]}}]}

class BridgeTests(unittest.TestCase):
    def test_native_history_conversion(self):
        body = translate(request({"role": "user", "content": "Hello"},
                                 {"role": "assistant", "content": "Welcome"}))
        self.assertEqual([x["role"] for x in body["contents"]], ["user", "model", "user"])
        self.assertIn("Nyra", body["systemInstruction"]["parts"][0]["text"])
        self.assertNotIn("tools", body)
        self.assertEqual(body["generationConfig"]["maxOutputTokens"], 256)

    def test_bad_requests(self):
        for payload in (None, {"stream": True}, request({"role": "tool", "content": "x"}),
                        request({"role": "user", "content": "x" * 513},
                                {"role": "assistant", "content": "x"}),
                        request(*([{"role": "user", "content": "x"},
                                   {"role": "assistant", "content": "x"}] * 4))):
            with self.assertRaises(ValueError):
                translate(payload)

    def test_response(self):
        self.assertEqual(extract_reply(response(" Hello\n traveler. ")), "Hello traveler.")
        self.assertEqual(len(extract_reply(response("a" * 1000))), 512)
        for payload in ({}, {"candidates": []}, response("blocked", "SAFETY"),
                        response("", "STOP"), response("partial", "MAX_TOKENS")):
            with self.assertRaises(ValueError):
                extract_reply(payload)

    def test_transport(self):
        class FakeOpener:
            def open(self, req, timeout):
                self.req, self.timeout = req, timeout
                return io.BytesIO(json.dumps(response()).encode())
        fake = FakeOpener()
        self.assertEqual(generate(request(), "fake-key", "gemini-3.5-flash-lite", fake),
                         "Welcome, traveler.")
        self.assertEqual(fake.req.full_url, "https://generativelanguage.googleapis.com/v1beta/models/gemini-3.5-flash-lite:generateContent")
        self.assertEqual(fake.req.get_header("X-goog-api-key"), "fake-key")
        self.assertNotIn(b"fake-key", fake.req.data)
        self.assertEqual(fake.timeout, 18)
        with self.assertRaises(ValueError):
            generate(request(), "fake-key", "../bad", fake)

if __name__ == "__main__":
    unittest.main()
