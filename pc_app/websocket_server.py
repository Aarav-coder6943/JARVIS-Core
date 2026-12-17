import asyncio
import json
from typing import Optional, Set, Callable, Any
from config import config


class WebSocketServer:
    def __init__(self):
        self._server = None
        self._clients: Set[Any] = set()
        self._running = False
        self._on_message: Optional[Callable] = None

    async def start(self, on_message: Optional[Callable] = None):
        self._on_message = on_message
        self._running = True

        try:
            import websockets
            host = config.get("websocket", "host")
            port = config.get("websocket", "port")
            self._server = await websockets.serve(
                self._handle_client,
                host,
                port,
                ping_interval=20,
                ping_timeout=10
            )
            print(f"WebSocket server running on ws://{host}:{port}")
        except ImportError:
            print("websockets package not installed, falling back to HTTP")
            await self._start_http_fallback()
        except Exception as e:
            print(f"WebSocket server error: {e}")
            await self._start_http_fallback()

    async def _start_http_fallback(self):
        from flask import Flask, request, jsonify
        from flask_cors import CORS
        import threading

        app = Flask(__name__)
        CORS(app)

        @app.route("/state", methods=["POST"])
        def update_state():
            data = request.json
            if data and self._on_message:
                asyncio.run_coroutine_threadsafe(
                    self._on_message("http_client", data),
                    asyncio.get_event_loop()
                )
            return jsonify({"status": "ok"})

        @app.route("/health", methods=["GET"])
        def health():
            return jsonify({"status": "alive"})

        host = config.get("http", "host")
        port = config.get("http", "port")
        thread = threading.Thread(
            target=app.run,
            kwargs={"host": host, "port": port, "debug": False, "use_reloader": False},
            daemon=True
        )
        thread.start()
        print(f"HTTP fallback server running on http://{host}:{port}")

    async def _handle_client(self, websocket):
        self._clients.add(websocket)
        try:
            async for message in websocket:
                if self._on_message:
                    await self._on_message(websocket, message)
        except Exception:
            pass
        finally:
            self._clients.discard(websocket)

    async def broadcast(self, data: dict):
        message = json.dumps(data)
        disconnected = set()

        for client in self._clients:
            try:
                await client.send(message)
            except Exception:
                disconnected.add(client)

        self._clients -= disconnected

    async def send_to(self, client, data: dict):
        try:
            await client.send(json.dumps(data))
        except Exception:
            self._clients.discard(client)

    def get_client_count(self) -> int:
        return len(self._clients)

    async def stop(self):
        self._running = False
        if self._server:
            self._server.close()
            await self._server.wait_closed()
