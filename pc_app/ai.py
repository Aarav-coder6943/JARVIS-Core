import asyncio
import aiohttp
import json
from typing import Optional
from config import config


class AIProvider:
    def __init__(self):
        self.session: Optional[aiohttp.ClientSession] = None
        self._history = []
        self._provider = config.get("ai", "provider")
        self._system_prompt = config.get("ai", "system_prompt")

    async def start(self):
        self.session = aiohttp.ClientSession()

    async def stop(self):
        if self.session:
            await self.session.close()

    async def ask(self, prompt: str, stream: bool = True) -> str:
        provider = config.get("ai", "provider")
        self._history.append({"role": "user", "content": prompt})

        try:
            if provider == "ollama":
                return await self._ask_ollama(prompt, stream)
            elif provider == "openai":
                return await self._ask_openai(prompt, stream)
            elif provider == "gemini":
                return await self._ask_gemini(prompt, stream)
            else:
                return f"Unknown provider: {provider}"
        except Exception as e:
            return f"AI error: {str(e)}"

    async def _ask_ollama(self, prompt: str, stream: bool = True) -> str:
        url = f"{config.get('ai', 'ollama', 'base_url')}/api/chat"
        payload = {
            "model": config.get("ai", "ollama", "model"),
            "messages": [{"role": "system", "content": self._system_prompt}] + self._history[-10:],
            "stream": stream,
            "options": {
                "temperature": config.get("ai", "ollama", "temperature"),
                "num_predict": config.get("ai", "ollama", "max_tokens"),
            }
        }
        async with self.session.post(url, json=payload) as resp:
            if stream:
                full_response = ""
                async for line in resp.content:
                    if line:
                        try:
                            chunk = json.loads(line)
                            if "message" in chunk and "content" in chunk["message"]:
                                full_response += chunk["message"]["content"]
                        except json.JSONDecodeError:
                            pass
                result = full_response
            else:
                data = await resp.json()
                result = data.get("message", {}).get("content", "")

        self._history.append({"role": "assistant", "content": result})
        return result

    async def _ask_openai(self, prompt: str, stream: bool = True) -> str:
        api_key = config.get("ai", "openai", "api_key")
        if not api_key:
            return "OpenAI API key not configured"

        url = "https://api.openai.com/v1/chat/completions"
        headers = {
            "Authorization": f"Bearer {api_key}",
            "Content-Type": "application/json"
        }
        payload = {
            "model": config.get("ai", "openai", "model"),
            "messages": [{"role": "system", "content": self._system_prompt}] + self._history[-10:],
            "temperature": config.get("ai", "openai", "temperature"),
            "max_tokens": config.get("ai", "openai", "max_tokens"),
            "stream": stream
        }

        async with self.session.post(url, json=payload, headers=headers) as resp:
            if stream:
                full_response = ""
                async for line in resp.content:
                    if line:
                        line = line.decode("utf-8", errors="ignore").strip()
                        if line.startswith("data: ") and not line.endswith("[DONE]"):
                            try:
                                chunk = json.loads(line[6:])
                                delta = chunk.get("choices", [{}])[0].get("delta", {})
                                if "content" in delta:
                                    full_response += delta["content"]
                            except json.JSONDecodeError:
                                pass
                result = full_response
            else:
                data = await resp.json()
                result = data.get("choices", [{}])[0].get("message", {}).get("content", "")

        self._history.append({"role": "assistant", "content": result})
        return result

    async def _ask_gemini(self, prompt: str, stream: bool = True) -> str:
        api_key = config.get("ai", "gemini", "api_key")
        if not api_key:
            return "Gemini API key not configured"

        model = config.get("ai", "gemini", "model")
        url = f"https://generativelanguage.googleapis.com/v1beta/models/{model}:generateContent?key={api_key}"
        payload = {
            "contents": [{
                "parts": [{"text": f"{self._system_prompt}\n\nUser: {prompt}"}]
            }],
            "generationConfig": {
                "temperature": config.get("ai", "gemini", "temperature"),
                "maxOutputTokens": config.get("ai", "gemini", "max_tokens"),
            }
        }

        async with self.session.post(url, json=payload) as resp:
            data = await resp.json()
            candidates = data.get("candidates", [])
            if candidates:
                parts = candidates[0].get("content", {}).get("parts", [])
                result = "".join(p.get("text", "") for p in parts)
            else:
                result = "No response from Gemini"

        self._history.append({"role": "assistant", "content": result})
        return result

    def clear_history(self):
        self._history.clear()
