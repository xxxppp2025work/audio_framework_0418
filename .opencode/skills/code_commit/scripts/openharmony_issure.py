import http.client
import json

conn = http.client.HTTPSConnection("api.gitcode.com")
payload = json.dumps({
  "repo": "multimedia_player_framework",
  "title": "test123",
  "body": "shdi",
  "labels": "string",
})
headers = {
  'Content-Type': 'application/json',
  'Accept': 'application/json'
}
conn.request("POST", "/api/v5/repos/openharmony/issues?access_token=Dae_RxmjESxuQ4YtcqR5_n9d", payload, headers)
res = conn.getresponse()
data = res.read()
print(data.decode("utf-8"))