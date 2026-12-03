"""Exercise selection persistence on an isolated manifest and ephemeral port."""
import json
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
from threading import Thread
from urllib.request import Request, urlopen
from urllib.error import HTTPError

sys.path.insert(0, str(Path(__file__).resolve().parents[1]/"tools"))
import studio

with tempfile.TemporaryDirectory() as directory:
    studio.VOTES=Path(directory)/"selections.json"
    with studio.ThreadingHTTPServer(("127.0.0.1",0), studio.Studio) as server:
        origin=f"http://127.0.0.1:{server.server_port}"
        t=Thread(target=server.serve_forever,daemon=True)
        t.start()
        def save(key,choice):
            request=Request(origin+"/selections",json.dumps({"id":key,"choice":choice}).encode(),
                            {"Origin":origin,"Content-Type":"application/json"})
            with urlopen(request) as response:
                return json.load(response)
        try:
            for route in ["/gallery/","/preview/","/gallery/catalog.json","/preview/Moonrise.mp3"]:
                with urlopen(origin+route) as response:
                    assert response.status==200
            keys=["test-a","test-b","test-c"]
            with ThreadPoolExecutor(3) as pool:
                list(pool.map(save,keys,["Approved","Maybe","Rejected"]))
            assert studio.votes()==dict(zip(keys,["Approved","Maybe","Rejected"]))
            assert save("test-a","Unreviewed")=={"test-b":"Maybe","test-c":"Rejected"}
            try:
                save("test-d","invalid")
                raise AssertionError("invalid vote accepted")
            except HTTPError as e:
                assert e.code==400
        finally:
            server.shutdown()
            t.join()
print("OK: preview, catalog, audio delivery, three simultaneous decisions, persist, undo, invalid vote")

