// Liaison avec le programme ViceCut.exe. Dans un navigateur ordinaire, un décor remplace le jeu.
const hote = {
  reel: !!(window.chrome && window.chrome.webview),
  envoyer(m) { if (this.reel) window.chrome.webview.postMessage(JSON.stringify(m)); },
  ecouter(f) { if (this.reel) window.chrome.webview.addEventListener('message', (e) => f(e.data)); },
};
