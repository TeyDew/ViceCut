// Tous les textes de ViceCut : français|anglais|espagnol|allemand|italien|portugais du Brésil. Une phrase par ligne.
// {0} tient la place de n'importe quoi, #0 celle d'un nombre. Pas de barre verticale dans une phrase.
// Un texte ajouté ou changé dans l'interface se change ici aussi, dans toutes les langues ; tests/test_languages.mjs vérifie.
const TEXTES = String.raw`
Arrêter et garder la piste|Stop and keep the track|Parar y guardar la pista|Stoppen und Spur behalten|Ferma e tieni la traccia|Parar e manter a faixa
Attendre encore|Keep waiting|Seguir esperando|Weiter warten|Aspetta ancora|Continuar esperando
Lancer la piste|Start the track|Iniciar la pista|Spur starten|Avvia la traccia|Iniciar a faixa
Revenir à l’éditeur avec elle|Go back to the editor with it|Volver al editor con ella|Mit ihr zurück in den Editor|Torna all’editor con lei|Voltar ao editor com ela
Arrêter le décompte|Stop the countdown|Parar la cuenta atrás|Countdown stoppen|Ferma il conto alla rovescia|Parar a contagem
Trois secondes de décompte, puis ça tourne|Three-second countdown, then it’s rolling|Tres segundos de cuenta atrás y a rodar|Drei Sekunden Countdown, dann läuft die Aufnahme|Tre secondi di conto alla rovescia, poi si gira|Três segundos de contagem e está gravando
Le clip se met encore en place|The clip is still getting into place|El clip aún se está preparando|Der Clip wird noch vorbereitet|La clip si sta ancora preparando|O clipe ainda está se preparando
Refaire depuis le départ|Redo from the start|Repetir desde el principio|Von vorn aufnehmen|Rifai dall’inizio|Refazer do início
Annuler la piste|Cancel the track|Cancelar la pista|Spur verwerfen|Annulla la traccia|Cancelar a faixa
Ce qui vient d’être joué est jeté|What you just played is thrown away|Se descarta lo que acabas de grabar|Das gerade Gespielte wird verworfen|Quello che hai appena girato viene scartato|O que você acabou de gravar é descartado
Revenir à l’éditeur sans rien ajouter|Go back to the editor without adding anything|Volver al editor sin añadir nada|Zurück in den Editor, ohne etwas hinzuzufügen|Torna all’editor senza aggiungere nulla|Voltar ao editor sem adicionar nada
Arrêter l’enregistrement|Stop recording|Detener la grabación|Aufnahme stoppen|Ferma la registrazione|Parar a gravação
En cours depuis {0}|Running for {0}|En curso desde hace {0}|Läuft seit {0}|In corso da {0}|Em andamento há {0}
Enregistrer|Record|Grabar|Aufnehmen|Registra|Gravar
Tout ce qui vit autour de toi|Everything alive around you|Todo lo que ocurre a tu alrededor|Alles, was um dich herum lebt|Tutto ciò che vive intorno a te|Tudo o que vive ao seu redor
Fermer l’éditeur|Close the editor|Cerrar el editor|Editor schließen|Chiudi l’editor|Fechar o editor
Retourner dans le jeu|Go back to the game|Volver al juego|Zurück ins Spiel|Torna al gioco|Voltar ao jogo
Ouvrir l’éditeur|Open the editor|Abrir el editor|Editor öffnen|Apri l’editor|Abrir o editor
Monter et filmer tes clips|Edit and film your clips|Monta y filma tus clips|Deine Clips schneiden und filmen|Monta e filma le tue clip|Edite e filme seus clipes
Recharger le mod|Reload the mod|Recargar el mod|Mod neu laden|Ricarica la mod|Recarregar o mod
Une nouvelle version est prête|A new version is ready|Hay una nueva versión lista|Eine neue Version ist bereit|È pronta una nuova versione|Uma nova versão está pronta
Prendre en compte les modifications|Apply the changes|Aplicar los cambios|Änderungen übernehmen|Applica le modifiche|Aplicar as alterações
Menu de ViceCut|ViceCut menu|Menú de ViceCut|ViceCut-Menü|Menu di ViceCut|Menu do ViceCut
Nouvelle version|New version|Nueva versión|Neue Version|Nuova versione|Nova versão
Tes projets|Your projects|Tus proyectos|Deine Projekte|I tuoi progetti|Seus projetos
Rendre la vidéo|Render the video|Renderizar el vídeo|Video rendern|Renderizza il video|Renderizar o vídeo
Outils|Tools|Herramientas|Werkzeuge|Strumenti|Ferramentas
Raccourcis clavier|Keyboard shortcuts|Atajos de teclado|Tastenkürzel|Scorciatoie da tastiera|Atalhos do teclado
Raccourcis|Shortcuts|Atajos|Tastenkürzel|Scorciatoie|Atalhos
À propos|About|Acerca de|Über|Informazioni|Sobre
Voir l’image en plein écran (F)|View the picture full screen (F)|Ver la imagen a pantalla completa (F)|Bild im Vollbild ansehen (F)|Vedi l’immagine a schermo intero (F)|Ver a imagem em tela cheia (F)
Plein écran|Full screen|Pantalla completa|Vollbild|Schermo intero|Tela cheia
Dans le film|In the film|En la película|Im Film|Nel film|No filme
Chercher : mouette, moto, carton…|Search: gull, motorbike, box…|Buscar: gaviota, moto, caja…|Suchen: Möwe, Motorrad, Karton…|Cerca: gabbiano, moto, scatola…|Buscar: gaivota, moto, caixa…
Chercher dans le film|Search in the film|Buscar en la película|Im Film suchen|Cerca nel film|Buscar no filme
Effacer la recherche (Échap)|Clear the search (Esc)|Borrar la búsqueda (Esc)|Suche löschen (Esc)|Cancella la ricerca (Esc)|Limpar a busca (Esc)
Effacer la recherche|Clear the search|Borrar la búsqueda|Suche löschen|Cancella la ricerca|Limpar a busca
Quand|When|Cuándo|Wann|Quando|Quando
Annuler (Ctrl Z)|Undo (Ctrl Z)|Deshacer (Ctrl Z)|Rückgängig (Strg Z)|Annulla (Ctrl Z)|Desfazer (Ctrl Z)
Rétablir (Ctrl Y)|Redo (Ctrl Y)|Rehacer (Ctrl Y)|Wiederholen (Strg Y)|Ripeti (Ctrl Y)|Refazer (Ctrl Y)
Quitter l’éditeur|Leave the editor|Salir del editor|Editor verlassen|Esci dall’editor|Sair do editor
À cet instant|At this moment|En este instante|In diesem Moment|In questo istante|Neste instante
Tout le clip|Whole clip|Todo el clip|Ganzer Clip|Tutta la clip|Clipe inteiro
objet {0}|object {0}|objeto {0}|Objekt {0}|oggetto {0}|objeto {0}
#0 absent tout près|#0 missing nearby|#0 ausente cerca|#0 fehlt in der Nähe|#0 assente qui vicino|#0 ausente por perto
#0 absents tout près|#0 missing nearby|#0 ausentes cerca|#0 fehlen in der Nähe|#0 assenti qui vicino|#0 ausentes por perto
Ton jeu, en pause|Your game, paused|Tu juego, en pausa|Dein Spiel, pausiert|Il tuo gioco, in pausa|Seu jogo, pausado
Remise en place de la scène{0}|Setting the scene back up{0}|Recolocando la escena{0}|Szene wird wieder aufgebaut{0}|Ripristino della scena{0}|Remontando a cena{0}
Remise en place de la scène|Setting the scene back up|Recolocando la escena|Szene wird wieder aufgebaut|Ripristino della scena|Remontando a cena
Retour dans ta partie|Back to your game|De vuelta a tu partida|Zurück ins Spiel|Ritorno alla partita|De volta ao seu jogo
Chargement du clip|Loading the clip|Cargando el clip|Clip wird geladen|Caricamento della clip|Carregando o clipe
Lire|Play|Reproducir|Abspielen|Riproduci|Reproduzir
Lire (Espace)|Play (Space)|Reproducir (Espacio)|Abspielen (Leertaste)|Riproduci (Spazio)|Reproduzir (Espaço)
Où en est le film|Position in the film|Posición en la película|Position im Film|Posizione nel film|Posição no filme
Quitter le plein écran (Échap)|Exit full screen (Esc)|Salir de pantalla completa (Esc)|Vollbild beenden (Esc)|Esci da schermo intero (Esc)|Sair da tela cheia (Esc)
Quitter le plein écran|Exit full screen|Salir de pantalla completa|Vollbild beenden|Esci da schermo intero|Sair da tela cheia
Supprimer « {0} » ?|Delete “{0}”?|¿Eliminar «{0}»?|„{0}“ löschen?|Eliminare «{0}»?|Excluir “{0}”?
Ses fichiers vont dans la corbeille de Windows. Tu peux les en ressortir tant qu’elle n’est pas vidée.|Its files go to the Windows recycle bin. You can restore them until it is emptied.|Sus archivos van a la papelera de Windows. Puedes recuperarlos mientras no la vacíes.|Die Dateien landen im Windows-Papierkorb. Du kannst sie wiederherstellen, solange er nicht geleert wird.|I suoi file vanno nel cestino di Windows. Puoi recuperarli finché non lo svuoti.|Os arquivos vão para a lixeira do Windows. Você pode restaurá-los enquanto ela não for esvaziada.
Supprimer {0}|Delete {0}|Eliminar {0}|{0} löschen|Elimina {0}|Excluir {0}
{0} avec lui.|{0} along with it.|{0} con él.|{0} ebenfalls.|{0} con lei.|{0} junto com ele.
Ses #0 pistes ajoutées partent|Its #0 added tracks go|Sus #0 pistas añadidas se van|Seine #0 zusätzlichen Spuren verschwinden|Le sue #0 tracce aggiunte se ne vanno|Suas #0 faixas adicionadas vão
Sa piste ajoutée part|Its added track goes|Su pista añadida se va|Seine zusätzliche Spur verschwindet|La sua traccia aggiunta se ne va|Sua faixa adicionada vai
Ce clip est dans le film : {0}.|This clip is in the film: {0}.|Este clip está en la película: {0}.|Dieser Clip ist im Film: {0}.|Questa clip è nel film: {0}.|Este clipe está no filme: {0}.
ses #0 morceaux seront retirés|its #0 pieces will be removed|se quitarán sus #0 fragmentos|seine #0 Abschnitte werden entfernt|i suoi #0 pezzi saranno rimossi|seus #0 trechos serão removidos
son morceau sera retiré|its piece will be removed|se quitará su fragmento|sein Abschnitt wird entfernt|il suo pezzo sarà rimosso|seu trecho será removido
{0} : {1}. Ce clip y sera introuvable.|{0}: {1}. This clip will be missing there.|{0}: {1}. Este clip no se encontrará allí.|{0}: {1}. Dort wird dieser Clip fehlen.|{0}: {1}. Lì questa clip risulterà mancante.|{0}: {1}. Este clipe não será encontrado neles.
D’autres projets s’en servent|Other projects use it|Otros proyectos lo usan|Andere Projekte verwenden ihn|Altri progetti la usano|Outros projetos o usam
Un autre projet s’en sert|Another project uses it|Otro proyecto lo usa|Ein anderes Projekt verwendet ihn|Un altro progetto la usa|Outro projeto o usa
Garder la piste|Keep the track|Conservar la pista|Spur behalten|Tieni la traccia|Manter a faixa
Garder le clip|Keep the clip|Conservar el clip|Clip behalten|Tieni la clip|Manter o clipe
Supprimer la piste|Delete the track|Eliminar la pista|Spur löschen|Elimina la traccia|Excluir a faixa
Supprimer le clip|Delete the clip|Eliminar el clip|Clip löschen|Elimina la clip|Excluir o clipe
À propos de ViceCut|About ViceCut|Acerca de ViceCut|Über ViceCut|Informazioni su ViceCut|Sobre o ViceCut
Fermer|Close|Cerrar|Schließen|Chiudi|Fechar
Version {0}. L’enregistrement, la lecture des clips dans le jeu, les coupes, la vitesse, les caméras, les lumières, l’heure, la météo, les effets et le rendu en vidéo marchent.|Version {0}. Recording, playing clips back in the game, cuts, speed, cameras, lights, time of day, weather, effects and video rendering all work.|Versión {0}. Funcionan la grabación, la reproducción de clips en el juego, los cortes, la velocidad, las cámaras, las luces, la hora, el tiempo, los efectos y el renderizado de vídeo.|Version {0}. Aufnahme, Wiedergabe der Clips im Spiel, Schnitte, Tempo, Kameras, Lichter, Uhrzeit, Wetter, Effekte und Videorendering funktionieren.|Versione {0}. Funzionano la registrazione, la riproduzione delle clip nel gioco, i tagli, la velocità, le camere, le luci, l’ora, il meteo, gli effetti e il rendering video.|Versão {0}. Funcionam a gravação, a reprodução dos clipes no jogo, os cortes, a velocidade, as câmeras, as luzes, a hora, o clima, os efeitos e a renderização de vídeo.
Rechargement du mod…|Reloading the mod…|Recargando el mod…|Mod wird neu geladen…|Ricaricamento della mod…|Recarregando o mod…
Remettre le son|Unmute|Activar el sonido|Ton einschalten|Riattiva l’audio|Ativar o som
Couper le son|Mute|Silenciar|Ton ausschalten|Disattiva l’audio|Silenciar
Clip posé. Appuie sur Espace pour le lire.|Clip placed. Press Space to play it.|Clip colocado. Pulsa Espacio para reproducirlo.|Clip platziert. Drücke die Leertaste zum Abspielen.|Clip posizionata. Premi Spazio per riprodurla.|Clipe colocado. Aperte Espaço para reproduzir.
Clip ajouté à la fin du film.|Clip added at the end of the film.|Clip añadido al final de la película.|Clip am Ende des Films hinzugefügt.|Clip aggiunta alla fine del film.|Clipe adicionado ao fim do filme.
Clip ajouté à la tête de lecture.|Clip added at the playhead.|Clip añadido en el cabezal.|Clip am Abspielkopf hinzugefügt.|Clip aggiunta alla testina.|Clipe adicionado no cursor.
Clip supprimé.|Clip deleted.|Clip eliminado.|Clip gelöscht.|Clip eliminata.|Clipe excluído.
Place la tête de lecture au milieu d’un morceau pour le couper.|Put the playhead in the middle of a piece to cut it.|Pon el cabezal en medio de un fragmento para cortarlo.|Setze den Abspielkopf in die Mitte eines Abschnitts, um ihn zu schneiden.|Metti la testina in mezzo a un pezzo per tagliarlo.|Coloque o cursor no meio de um trecho para cortá-lo.
Repère {0}|Marker {0}|Marcador {0}|Marker {0}|Marcatore {0}|Marcador {0}
Un rendu est en cours : annule-le d’abord pour ouvrir le menu.|A render is running: cancel it first to open the menu.|Hay un renderizado en curso: cancélalo antes para abrir el menú.|Es läuft gerade ein Rendering: Brich es zuerst ab, um das Menü zu öffnen.|È in corso un rendering: annullalo prima di aprire il menu.|Há uma renderização em andamento: cancele-a antes para abrir o menu.
{0} : pas encore branché.|{0}: not connected yet.|{0}: aún no disponible.|{0}: noch nicht verfügbar.|{0}: non ancora disponibile.|{0}: ainda não disponível.
Film sans titre|Untitled film|Película sin título|Film ohne Titel|Film senza titolo|Filme sem título
Film sans titre #0|Untitled film #0|Película sin título #0|Film ohne Titel #0|Film senza titolo #0|Filme sem título #0
Enregistrement gardé : {0}, #1 personnages, #2 véhicules, #3 objets.|Recording saved: {0}, #1 characters, #2 vehicles, #3 objects.|Grabación guardada: {0}, #1 personajes, #2 vehículos, #3 objetos.|Aufnahme gespeichert: {0}, #1 Figuren, #2 Fahrzeuge, #3 Objekte.|Registrazione salvata: {0}, #1 personaggi, #2 veicoli, #3 oggetti.|Gravação salva: {0}, #1 personagens, #2 veículos, #3 objetos.
Langue|Language|Idioma|Sprache|Lingua|Idioma
Choisis la langue de ViceCut.|Choose ViceCut’s language.|Elige el idioma de ViceCut.|Wähle die Sprache von ViceCut.|Scegli la lingua di ViceCut.|Escolha o idioma do ViceCut.
Fumée|Smoke|Humo|Rauch|Fumo|Fumaça
Feu|Fire|Fuego|Feuer|Fuoco|Fogo
Étincelles|Sparks|Chispas|Funken|Scintille|Faíscas
Explosions|Explosions|Explosiones|Explosionen|Esplosioni|Explosões
Eau|Water|Agua|Wasser|Acqua|Água
Divers|Misc|Varios|Sonstiges|Varie|Diversos
Fumigène|Smoke flare|Bengala de humo|Rauchfackel|Fumogeno|Sinalizador de fumaça
Colonne épaisse|Thick column|Columna densa|Dichte Säule|Colonna densa|Coluna densa
Grand panache|Big plume|Gran penacho|Große Rauchfahne|Grande pennacchio|Grande pluma
Filet léger|Thin wisp|Hilo ligero|Dünner Faden|Filo leggero|Fio leve
Fumée d’incendie|Fire smoke|Humo de incendio|Brandrauch|Fumo d’incendio|Fumaça de incêndio
Feu qui couve|Smouldering fire|Fuego latente|Schwelbrand|Fuoco che cova|Fogo latente
Fumée rasante|Low smoke|Humo rasante|Bodenrauch|Fumo radente|Fumaça rasteira
Brume de fumée|Smoke haze|Bruma de humo|Rauchschleier|Foschia di fumo|Névoa de fumaça
Nuage toxique|Toxic cloud|Nube tóxica|Giftwolke|Nube tossica|Nuvem tóxica
Vapeur|Steam|Vapor|Dampf|Vapore|Vapor
Jet de vapeur|Steam jet|Chorro de vapor|Dampfstrahl|Getto di vapore|Jato de vapor
Échappement noir|Black exhaust|Escape negro|Schwarzer Auspuffrauch|Scarico nero|Escapamento preto
Fumée de pneu|Tyre smoke|Humo de neumático|Reifenrauch|Fumo di gomme|Fumaça de pneu
Feu de camp|Campfire|Hoguera|Lagerfeuer|Falò|Fogueira
Bûcher|Bonfire|Pira|Scheiterhaufen|Pira|Fogueira grande
Baril en feu|Burning barrel|Barril en llamas|Brennendes Fass|Barile in fiamme|Barril em chamas
Brasero|Brazier|Brasero|Feuerschale|Braciere|Braseiro
Torche|Torch|Antorcha|Fackel|Torcia|Tocha
Moteur en feu|Engine fire|Motor en llamas|Motorbrand|Motore in fiamme|Motor em chamas
Épave en feu|Burning wreck|Chatarra en llamas|Brennendes Wrack|Relitto in fiamme|Destroços em chamas
Grand incendie|Large blaze|Gran incendio|Großbrand|Grande incendio|Grande incêndio
Flaque en feu|Burning puddle|Charco en llamas|Brennende Pfütze|Pozza in fiamme|Poça em chamas
Mur de feu|Wall of fire|Muro de fuego|Feuerwand|Muro di fuoco|Muro de fogo
Fenêtre en feu|Burning window|Ventana en llamas|Brennendes Fenster|Finestra in fiamme|Janela em chamas
Torchère|Gas flare|Antorcha industrial|Gasfackel|Torcia industriale|Chama de refinaria
Feu de détresse|Distress flare|Bengala de emergencia|Notfackel|Razzo di segnalazione|Sinalizador de emergência
Réacteur|Jet engine|Reactor|Triebwerk|Reattore|Turbina
Nitro|Nitro|Nitro|Nitro|Nitro|Nitro
Pluie de braises|Ember rain|Lluvia de brasas|Glutregen|Pioggia di braci|Chuva de brasas
Braises volantes|Flying embers|Brasas volando|Fliegende Glut|Braci volanti|Brasas voando
Court-circuit|Short circuit|Cortocircuito|Kurzschluss|Cortocircuito|Curto-circuito
Arc électrique|Electric arc|Arco eléctrico|Lichtbogen|Arco elettrico|Arco elétrico
Gerbe d’étincelles|Spark burst|Lluvia de chispas|Funkengarbe|Getto di scintille|Jorro de faíscas
Boîtier qui saute|Blowing fuse box|Caja eléctrica|Sicherungskasten|Quadro che salta|Caixa elétrica
Soudure|Welding|Soldadura|Schweißen|Saldatura|Solda
Meuleuse|Grinder|Amoladora|Schleifmaschine|Smerigliatrice|Esmerilhadeira
Disqueuse|Disc cutter|Radial|Trennschleifer|Flessibile|Cortadora de disco
Métal qui frotte|Scraping metal|Metal rozando|Schleifendes Metall|Metallo che striscia|Metal raspando
Cierge magique|Sparkler|Bengala|Wunderkerze|Stellina|Estrelinha
Explosion|Explosion|Explosión|Explosion|Esplosione|Explosão
Grande explosion|Big explosion|Gran explosión|Große Explosion|Grande esplosione|Explosão grande
Petite explosion|Small explosion|Pequeña explosión|Kleine Explosion|Piccola esplosione|Explosão pequena
Voiture|Car|Coche|Auto|Auto|Carro
Roquette|Rocket|Cohete|Rakete|Razzo|Foguete
Grenade|Grenade|Granada|Granate|Granata|Granada
Dynamite|Dynamite|Dinamita|Dynamit|Dinamite|Dinamite
Pompe à essence|Petrol pump|Surtidor|Zapfsäule|Pompa di benzina|Bomba de gasolina
Grenade aveuglante|Flashbang|Granada cegadora|Blendgranate|Granata stordente|Granada de luz
En plein ciel|Mid-air|En el aire|In der Luft|In cielo|No ar
Feu d’artifice|Firework|Fuegos artificiales|Feuerwerk|Fuochi d’artificio|Fogos de artifício
Jet d’eau|Water jet|Chorro de agua|Wasserstrahl|Getto d’acqua|Jato d’água
Geyser|Geyser|Géiser|Geysir|Geyser|Gêiser
Couronne d’eau|Water crown|Corona de agua|Wasserkrone|Corona d’acqua|Coroa d’água
Arroseur|Sprinkler|Aspersor|Rasensprenger|Irrigatore|Aspersor
Bouche d’incendie|Fire hydrant|Boca de incendios|Hydrant|Idrante|Hidrante
Embruns|Sea spray|Salpicadura de mar|Gischt|Spruzzi di mare|Borrifo do mar
Éclaboussure|Splash|Salpicadura|Spritzer|Schizzo|Respingo
Feuilles au vent|Leaves in the wind|Hojas al viento|Blätter im Wind|Foglie al vento|Folhas ao vento
Pluie de billets|Money rain|Lluvia de billetes|Geldregen|Pioggia di banconote|Chuva de dinheiro
Billets projetés|Bursting cash|Billetes al aire|Fliegende Scheine|Banconote in aria|Dinheiro no ar
Papiers projetés|Bursting papers|Papeles al aire|Fliegende Papiere|Carte in aria|Papéis no ar
ce VFX|this VFX|este VFX|diesen VFX|questo VFX|este VFX
le VFX|the VFX|el VFX|der VFX|il VFX|o VFX
VFX|VFX|VFX|VFX|VFX|VFX
Pose d’abord un clip dans le film.|Place a clip in the film first.|Pon primero un clip en la película.|Füge zuerst einen Clip in den Film ein.|Metti prima una clip nel film.|Coloque primeiro um clipe no filme.
Pose d’abord un clip dans le film|Place a clip in the film first|Pon primero un clip en la película|Füge zuerst einen Clip in den Film ein|Metti prima una clip nel film|Coloque primeiro um clipe no filme
La tête de lecture est à la fin du film : recule-la, le VFX commence où elle est.|The playhead is at the end of the film: move it back, the VFX starts where it is.|El cabezal está al final de la película: retrocédelo, el VFX empieza donde esté.|Der Abspielkopf steht am Filmende: Bewege ihn zurück, der VFX beginnt an seiner Position.|La testina è alla fine del film: portala indietro, il VFX inizia da lì.|O cursor está no fim do filme: volte um pouco, o VFX começa onde ele estiver.
{0} accroché à {1}.|{0} attached to {1}.|{0}: enganchado a {1}.|{0} an {1} befestigt.|{0}: agganciato a {1}.|{0}: preso a {1}.
{0} posé au milieu de l’image, à partir de la tête de lecture.|{0} placed in the middle of the picture, from the playhead.|{0}: colocado en el centro de la imagen, desde el cabezal.|{0} in der Bildmitte platziert, ab dem Abspielkopf.|{0}: posizionato al centro dell’immagine, dalla testina.|{0}: colocado no meio da imagem, a partir do cursor.
Place la tête de lecture sur ce VFX.|Put the playhead on this VFX.|Pon el cabezal sobre este VFX.|Setze den Abspielkopf auf diesen VFX.|Metti la testina su questo VFX.|Coloque o cursor sobre este VFX.
Aucun sol sous lui.|No ground below it.|No hay suelo debajo.|Kein Boden darunter.|Nessun terreno sotto.|Nenhum chão abaixo dele.
Posé sur ce que tu regardes, à la tête de lecture|Placed on what you’re looking at, at the playhead|Se coloca en lo que miras, en el cabezal|Wird am Abspielkopf auf das gesetzt, was du ansiehst|Posizionato su ciò che guardi, alla testina|Colocado no que você está olhando, no cursor
Dans l’image|In the picture|En la imagen|Im Bild|Nell’immagine|Na imagem
VFX du film|VFX in the film|VFX de la película|VFX im Film|VFX del film|VFX do filme
Voir où ils sont|Show where they are|Ver dónde están|Positionen zeigen|Mostra dove sono|Mostrar onde estão
Le VFX choisi se déplace (G), se tourne (R) et change de taille (T) avec les poignées posées dessus.|Move (G), rotate (R) and resize (T) the selected VFX with the handles shown on it.|Mueve (G), gira (R) y cambia de tamaño (T) el VFX elegido con sus controles en la imagen.|Den gewählten VFX mit den Griffen im Bild verschieben (G), drehen (R) und skalieren (T).|Sposta (G), ruota (R) e ridimensiona (T) il VFX scelto con le maniglie nell’immagine.|Mova (G), gire (R) e redimensione (T) o VFX escolhido com as alças na imagem.
caché|hidden|oculto|versteckt|nascosto|oculto
Aucun pour l’instant.|None yet.|Ninguno por ahora.|Noch keine.|Nessuno per ora.|Nenhum por enquanto.
Saturation|Saturation|Saturación|Sättigung|Saturazione|Saturação
À zéro, il garde la couleur que lui donne le jeu|At zero it keeps the colour the game gives it|A cero conserva el color que le da el juego|Bei null behält er die Farbe aus dem Spiel|A zero mantiene il colore dato dal gioco|Em zero, mantém a cor dada pelo jogo
Clarté|Brightness|Claridad|Helligkeit|Luminosità|Brilho
À gauche, plus sombre jusqu’au noir ; à droite, plus clair|Left: darker, down to black; right: lighter|Izquierda: más oscuro hasta el negro; derecha: más claro|Links dunkler bis Schwarz, rechts heller|A sinistra più scuro fino al nero, a destra più chiaro|À esquerda, mais escuro até o preto; à direita, mais claro
Opacité|Opacity|Opacidad|Deckkraft|Opacità|Opacidade
Taille|Size|Tamaño|Größe|Dimensione|Tamanho
Quantité|Amount|Cantidad|Menge|Quantità|Quantidade
Se répète|Repeats|Se repite|Wiederholt sich|Si ripete|Repete
toutes les {0}|every {0}|cada {0}|alle {0}|ogni {0}|a cada {0}
Volume|Volume|Volumen|Lautstärke|Volume|Volume
Apparaît en|Fades in over|Aparece en|Einblenden|Appare in|Aparece em
Disparaît en|Fades out over|Desaparece en|Ausblenden|Scompare in|Some em
Couleur|Colour|Color|Farbe|Colore|Cor
Reprendre la couleur que lui donne le jeu|Go back to the colour the game gives it|Recuperar el color que le da el juego|Zurück zur Farbe aus dem Spiel|Torna al colore dato dal gioco|Voltar à cor dada pelo jogo
Celle du jeu|Game colour|La del juego|Aus dem Spiel|Quello del gioco|A do jogo
Modèle|Model|Modelo|Modell|Modello|Modelo
Son|Sound|Sonido|Ton|Suono|Som
On l’entend de là où est la caméra : plus fort de près, à gauche ou à droite, ralenti avec le clip. Il est aussi dans la vidéo exportée.|You hear it from where the camera is: louder up close, to the left or right, slowed down with the clip. It is also in the exported video.|Se oye desde donde está la cámara: más fuerte de cerca, a izquierda o derecha, ralentizado con el clip. También está en el vídeo exportado.|Man hört ihn von der Kamera aus: lauter aus der Nähe, links oder rechts, verlangsamt mit dem Clip. Er ist auch im exportierten Video.|Si sente da dove si trova la camera: più forte da vicino, a sinistra o a destra, rallentato con la clip. È anche nel video esportato.|Ouve-se de onde está a câmera: mais alto de perto, à esquerda ou à direita, desacelerado com o clipe. Também está no vídeo exportado.
Poser au sol|Put on the ground|Poner en el suelo|Auf den Boden setzen|Metti a terra|Pôr no chão
Accroché|Attached to|Enganchado|Befestigt|Agganciato|Preso
Au décor|Scenery|Escenario|Umgebung|Scenario|Cenário
Caméra|Camera|Cámara|Kamera|Camera|Câmera
Sujet|Subject|Sujeto|Motiv|Soggetto|Sujeito
Une voiture, un objet ou un personnage : choisis-le dans la liste du bas, ou clique-le dans « Dans le film ». Le VFX garde sa place par rapport à lui et le suit.|A car, an object or a character: pick it in the list below, or click it in “In the film”. The VFX keeps its place relative to it and follows it.|Un coche, un objeto o un personaje: elígelo en la lista de abajo o haz clic en él en «En la película». El VFX mantiene su posición respecto a él y lo sigue.|Ein Auto, ein Objekt oder eine Figur: Wähle es unten in der Liste oder klicke es unter „Im Film“ an. Der VFX behält seine Position dazu und folgt ihm.|Un’auto, un oggetto o un personaggio: sceglilo nella lista in basso o cliccalo in «Nel film». Il VFX mantiene la sua posizione rispetto a lui e lo segue.|Um carro, um objeto ou um personagem: escolha na lista abaixo ou clique nele em “No filme”. O VFX mantém a posição em relação a ele e o segue.
Son sujet|Its subject|Su sujeto|Sein Motiv|Il suo soggetto|Seu sujeito
Il suit|It follows|Sigue|Folgt|Segue|Segue
Tout|All|Todo|Alles|Tutto|Tudo
Direction|Heading|Dirección|Richtung|Direzione|Direção
Place|Position|Posición|Position|Posizione|Posição
Son sujet n’est pas dans ce clip : ici, il reste sur place.|Its subject is not in this clip: here it stays put.|Su sujeto no está en este clip: aquí se queda quieto.|Sein Motiv ist nicht in diesem Clip: Hier bleibt er stehen.|Il suo soggetto non è in questa clip: qui resta fermo.|Seu sujeito não está neste clipe: aqui ele fica parado.
Déjà là au début|Already there at the start|Ya está al empezar|Schon am Anfang da|Già presente all’inizio|Já presente no início
Allumé, la fumée ou le feu est déjà installé quand il commence. Éteint, on le voit naître.|On: the smoke or fire is already going when it starts. Off: you see it begin.|Activado: el humo o el fuego ya está formado al empezar. Desactivado: se ve nacer.|An: Rauch oder Feuer ist beim Start schon voll da. Aus: Man sieht, wie es entsteht.|Attivo: il fumo o il fuoco è già presente all’inizio. Spento: lo si vede nascere.|Ligado: a fumaça ou o fogo já está formado no início. Desligado: você o vê surgir.
Visible|Visible|Visible|Sichtbar|Visibile|Visível
Bouts en douceur|Smooth ends|Extremos suaves|Weiche Enden|Estremi morbidi|Pontas suaves
En allure fluide, il démarre et s’arrête doucement au premier et au dernier point.|With fluid motion, it starts and stops gently at the first and last points.|Con ritmo fluido, arranca y se detiene suavemente en el primer y el último punto.|Bei fließender Bewegung startet und stoppt er sanft am ersten und letzten Punkt.|Con andamento fluido, parte e si ferma dolcemente al primo e all’ultimo punto.|No ritmo fluido, começa e para suavemente no primeiro e no último ponto.
Ajoute un deuxième point pour le faire bouger, grandir ou changer de couleur.|Add a second point to make it move, grow or change colour.|Añade un segundo punto para que se mueva, crezca o cambie de color.|Füge einen zweiten Punkt hinzu, damit er sich bewegt, wächst oder die Farbe ändert.|Aggiungi un secondo punto per farlo muovere, crescere o cambiare colore.|Adicione um segundo ponto para fazê-lo se mover, crescer ou mudar de cor.
Le poser sur ce qui est au milieu de l’image|Place it on whatever is in the middle of the picture|Colocarlo en lo que está en el centro de la imagen|Auf das setzen, was in der Bildmitte ist|Posizionalo su ciò che è al centro dell’immagine|Colocá-lo no que está no meio da imagem
Poser sur ce que je regarde|Place on what I’m looking at|Colocar en lo que miro|Dorthin setzen, wohin ich schaue|Posiziona su ciò che guardo|Colocar no que estou olhando
Dupliquer|Duplicate|Duplicar|Duplizieren|Duplica|Duplicar
Couper à la tête de lecture (C)|Cut at the playhead (C)|Cortar en el cabezal (C)|Am Abspielkopf schneiden (C)|Taglia alla testina (C)|Cortar no cursor (C)
Supprimer (Suppr)|Delete (Del)|Eliminar (Supr)|Löschen (Entf)|Elimina (Canc)|Excluir (Del)
Pour le faire bouger, grandir ou changer de couleur : avance la tête de lecture, ajoute un point avec +, puis déplace ou règle le VFX.|To make it move, grow or change colour: move the playhead forward, add a point with +, then move or adjust the VFX.|Para que se mueva, crezca o cambie de color: avanza el cabezal, añade un punto con + y mueve o ajusta el VFX.|Damit er sich bewegt, wächst oder die Farbe ändert: Abspielkopf vorrücken, mit + einen Punkt hinzufügen, dann den VFX verschieben oder einstellen.|Per farlo muovere, crescere o cambiare colore: avanza la testina, aggiungi un punto con +, poi sposta o regola il VFX.|Para fazê-lo se mover, crescer ou mudar de cor: avance o cursor, adicione um ponto com + e mova ou ajuste o VFX.
Aspect|Look|Aspecto|Aussehen|Aspetto|Aparência
Mouvement|Motion|Movimiento|Bewegung|Movimento|Movimento
L’accrocher à {0}|Attach it to {0}|Engancharlo a {0}|An {0} befestigen|Aggancialo a {0}|Prendê-lo a {0}
Y accrocher {0}|Attach {0} to it|Enganchar {0} aquí|{0} daran befestigen|Aggancia {0} qui|Prender {0} nele
Libre|Free|Libre|Frei|Libera|Livre
Reste où tu la poses|Stays where you put it|Se queda donde la pones|Bleibt, wo du sie hinstellst|Resta dove la metti|Fica onde você a coloca
Elle reste où tu la poses. Ajoute-lui des points pour la faire voyager.|It stays where you put it. Add points to make it travel.|Se queda donde la pones. Añádele puntos para que se desplace.|Sie bleibt, wo du sie hinstellst. Füge Punkte hinzu, damit sie sich bewegt.|Resta dove la metti. Aggiungi dei punti per farla viaggiare.|Fica onde você a coloca. Adicione pontos para fazê-la viajar.
Fixée|Mounted|Fijada|Montiert|Fissata|Fixada
Accrochée à un véhicule ou à quelqu’un|Attached to a vehicle or a person|Enganchada a un vehículo o a alguien|An einem Fahrzeug oder einer Person befestigt|Agganciata a un veicolo o a qualcuno|Presa a um veículo ou a alguém
Elle bouge avec son sujet, comme vissée dessus.|It moves with its subject, as if bolted on.|Se mueve con su sujeto, como atornillada a él.|Sie bewegt sich mit dem Motiv, wie angeschraubt.|Si muove con il soggetto, come avvitata sopra.|Move-se com o sujeito, como se estivesse parafusada nele.
Poursuite|Chase|Persecución|Verfolgung|Segue|Segue
Suit son sujet en souplesse|Follows its subject smoothly|Sigue a su sujeto con suavidad|Folgt dem Motiv geschmeidig|Segue il soggetto con morbidezza|Segue o sujeito suavemente
Elle garde sa distance et tourne avec son sujet, sans secousses.|It keeps its distance and turns with its subject, without jolts.|Mantiene la distancia y gira con su sujeto, sin sacudidas.|Sie hält Abstand und dreht sich ruckfrei mit dem Motiv.|Mantiene la distanza e gira con il soggetto, senza scossoni.|Mantém a distância e gira com o sujeito, sem trancos.
Regard|Look-at|Mirada|Blick|Sguardo|Olhar
Ne bouge pas, mais le suit des yeux|Stays put but keeps its eyes on it|No se mueve, pero lo sigue con la mirada|Steht still, behält es aber im Blick|Non si muove, ma lo segue con lo sguardo|Não se move, mas o acompanha com o olhar
Elle reste sur place et se tourne vers son sujet.|It stays in place and turns towards its subject.|Se queda en su sitio y se gira hacia su sujeto.|Sie bleibt an Ort und Stelle und dreht sich zum Motiv.|Resta sul posto e si gira verso il soggetto.|Fica no lugar e se vira para o sujeito.
Orbite|Orbit|Órbita|Orbit|Orbita|Órbita
Tourne autour de son sujet|Circles its subject|Gira alrededor de su sujeto|Kreist um das Motiv|Gira intorno al soggetto|Gira em torno do sujeito
Elle tourne autour de son sujet, ou d’un endroit fixe si tu l’en détaches.|It circles its subject, or a fixed spot if you detach it.|Gira alrededor de su sujeto, o de un lugar fijo si la sueltas.|Sie kreist um das Motiv oder um einen festen Ort, wenn du sie davon löst.|Gira intorno al soggetto, o a un punto fisso se la sganci.|Gira em torno do sujeito, ou de um lugar fixo se você a soltar.
Caméra du clip|Clip camera|Cámara del clip|Clip-Kamera|Camera della clip|Câmera do clipe
Place d’abord la tête de lecture sur un clip.|Put the playhead on a clip first.|Pon primero el cabezal sobre un clip.|Setze den Abspielkopf zuerst auf einen Clip.|Metti prima la testina su una clip.|Coloque primeiro o cursor sobre um clipe.
Le clip s’ouvre, un instant.|The clip is opening, one moment.|El clip se está abriendo, un momento.|Der Clip wird geöffnet, einen Moment.|La clip si sta aprendo, un attimo.|O clipe está abrindo, um instante.
Le clip s’ouvre encore : attends qu’il soit prêt.|The clip is still opening: wait until it’s ready.|El clip aún se está abriendo: espera a que esté listo.|Der Clip wird noch geöffnet: Warte, bis er bereit ist.|La clip si sta ancora aprendo: aspetta che sia pronta.|O clipe ainda está abrindo: espere ficar pronto.
Ces deux points sont à la même place : seul le zoom change entre eux.|These two points are in the same place: only the zoom changes between them.|Estos dos puntos están en el mismo sitio: entre ellos solo cambia el zoom.|Beide Punkte liegen an derselben Stelle: Dazwischen ändert sich nur der Zoom.|Questi due punti sono nello stesso posto: tra loro cambia solo lo zoom.|Estes dois pontos estão no mesmo lugar: só o zoom muda entre eles.
Place la tête de lecture dans le plan de cette caméra.|Put the playhead within this camera’s shot.|Pon el cabezal dentro del plano de esta cámara.|Setze den Abspielkopf in die Einstellung dieser Kamera.|Metti la testina nell’inquadratura di questa camera.|Coloque o cursor dentro do plano desta câmera.
{0} passe ici.|{0} moves here.|{0} pasa aquí.|{0} ist jetzt hier.|{0} passa qui.|{0} passa para cá.
{0} est ici.|{0} is here.|{0} está aquí.|{0} ist hier.|{0} è qui.|{0} está aqui.
Choisis d’abord une caméra.|Choose a camera first.|Elige primero una cámara.|Wähle zuerst eine Kamera.|Scegli prima una camera.|Escolha primeiro uma câmera.
Place la tête de lecture dans le plan de cette caméra : le point se pose là.|Put the playhead within this camera’s shot: the point goes there.|Pon el cabezal dentro del plano de esta cámara: el punto se coloca ahí.|Setze den Abspielkopf in die Einstellung dieser Kamera: Dort wird der Punkt gesetzt.|Metti la testina nell’inquadratura di questa camera: il punto va lì.|Coloque o cursor dentro do plano desta câmera: o ponto entra ali.
Le point qui était là a été déplacé.|The point that was there has been moved.|El punto que estaba ahí se ha movido.|Der vorhandene Punkt wurde verschoben.|Il punto che era lì è stato spostato.|O ponto que estava ali foi movido.
Deuxième point posé : la caméra va de l’un à l’autre.|Second point placed: the camera goes from one to the other.|Segundo punto colocado: la cámara va de uno a otro.|Zweiter Punkt gesetzt: Die Kamera fährt vom einen zum anderen.|Secondo punto posizionato: la camera va da uno all’altro.|Segundo ponto colocado: a câmera vai de um ao outro.
Point {0} posé.|Point {0} placed.|Punto {0} colocado.|Punkt {0} gesetzt.|Punto {0} posizionato.|Ponto {0} colocado.
La tête de lecture est à la fin du film : recule-la, la caméra commence où elle est.|The playhead is at the end of the film: move it back, the camera starts where it is.|El cabezal está al final de la película: retrocédelo, la cámara empieza donde esté.|Der Abspielkopf steht am Filmende: Bewege ihn zurück, die Kamera beginnt an seiner Position.|La testina è alla fine del film: portala indietro, la camera inizia da lì.|O cursor está no fim do filme: volte um pouco, a câmera começa onde ele estiver.
Choisis d’abord qui filmer, dans « Dans le film ».|First choose who to film, in “In the film”.|Elige primero a quién filmar, en «En la película».|Wähle zuerst unter „Im Film“, wen du filmen willst.|Scegli prima chi filmare, in «Nel film».|Escolha primeiro quem filmar, em “No filme”.
Caméra {0}|Camera {0}|Cámara {0}|Kamera {0}|Camera {0}|Câmera {0}
{0} remplace {1}.|{0} replaces {1}.|{0} sustituye a {1}.|{0} ersetzt {1}.|{0} sostituisce {1}.|{0} substitui {1}.
l’ancienne|the old one|la anterior|die alte|la precedente|a antiga
{0} prend la suite de {1} à partir d’ici.|{0} takes over from {1} from here.|{0} releva a {1} a partir de aquí.|{0} übernimmt ab hier von {1}.|{0} prende il posto di {1} da qui in poi.|{0} assume o lugar de {1} a partir daqui.
{0} posée là d’où tu regardes, à partir de la tête de lecture.|{0} placed at your viewpoint, from the playhead.|{0} colocada desde donde miras, a partir del cabezal.|{0} an deinem Blickpunkt platziert, ab dem Abspielkopf.|{0} posizionata dal tuo punto di vista, dalla testina.|{0} colocada de onde você está olhando, a partir do cursor.
Un endroit fixe|A fixed spot|Un lugar fijo|Ein fester Ort|Un punto fisso|Um lugar fixo
endroit fixe|fixed spot|lugar fijo|fester Ort|punto fisso|lugar fixo
Le centre|The centre|El centro|Die Mitte|Il centro|O centro
Attends que l’image de cette caméra soit là.|Wait for this camera’s picture to appear.|Espera a que aparezca la imagen de esta cámara.|Warte, bis das Bild dieser Kamera da ist.|Aspetta che compaia l’immagine di questa camera.|Espere a imagem desta câmera aparecer.
Droit devant|Straight ahead|Al frente|Geradeaus|Dritto davanti|Em frente
À partir d’ici, {0} regarde {1}.|From here, {0} looks at {1}.|A partir de aquí, {0} mira a {1}.|Ab hier schaut {0} auf {1}.|Da qui in poi {0} guarda {1}.|A partir daqui, {0} olha para {1}.
À partir d’ici, {0} regarde droit devant.|From here, {0} looks straight ahead.|A partir de aquí, {0} mira al frente.|Ab hier schaut {0} geradeaus.|Da qui in poi {0} guarda dritto davanti.|A partir daqui, {0} olha em frente.
Puis, dès ici|Then, from here|Luego, desde aquí|Dann ab hier|Poi, da qui|Depois, daqui
Comme avant|Same as before|Como antes|Wie zuvor|Come prima|Como antes
Avance la tête|Move playhead|Avanza el cabezal|Kopf vorrücken|Avanza la testina|Avance o cursor
Avance la tête de lecture, puis choisis : à partir de là, la caméra se tourne vers quelqu’un d’autre. Un point se pose à cet endroit.|Move the playhead forward, then choose: from there, the camera turns to someone else. A point is placed at that spot.|Avanza el cabezal y elige: a partir de ahí, la cámara se gira hacia otra persona. Se coloca un punto en ese lugar.|Rücke den Abspielkopf vor und wähle dann: Ab dort dreht sich die Kamera zu jemand anderem. An der Stelle wird ein Punkt gesetzt.|Avanza la testina, poi scegli: da lì la camera si gira verso qualcun altro. In quel punto viene messo un punto.|Avance o cursor e escolha: a partir dali, a câmera se vira para outra pessoa. Um ponto é colocado nesse lugar.
Elle arrête de suivre, à partir de la tête de lecture|It stops following, from the playhead|Deja de seguir a partir del cabezal|Ab dem Abspielkopf folgt sie nicht mehr|Smette di seguire, dalla testina|Para de seguir, a partir do cursor
Aller à ce point|Go to this point|Ir a este punto|Zu diesem Punkt|Vai a questo punto|Ir para este ponto
Enlever ce changement|Remove this change|Quitar este cambio|Diese Änderung entfernen|Rimuovi questo cambio|Remover esta mudança
{0} est accrochée à {1}.|{0} is attached to {1}.|{0} está enganchada a {1}.|{0} ist an {1} befestigt.|{0} è agganciata a {1}.|{0} está presa a {1}.
{0} tourne maintenant autour d’un endroit fixe.|{0} now circles a fixed spot.|{0} gira ahora alrededor de un lugar fijo.|{0} kreist jetzt um einen festen Ort.|{0} ora gira intorno a un punto fisso.|{0} agora gira em torno de um lugar fixo.
{0} est détachée : elle reste ici.|{0} is detached: it stays here.|{0} está suelta: se queda aquí.|{0} ist gelöst: Sie bleibt hier.|{0} è sganciata: resta qui.|{0} está solta: fica aqui.
{0} regarde {1}.|{0} looks at {1}.|{0} mira a {1}.|{0} schaut auf {1}.|{0} guarda {1}.|{0} olha para {1}.
Annuler|Cancel|Cancelar|Abbrechen|Annulla|Cancelar
Choisir dans « Dans le film »|Choose in “In the film”|Elegir en «En la película»|Unter „Im Film“ wählen|Scegli in «Nel film»|Escolher em “No filme”
Clique dans la liste|Click in the list|Haz clic en la lista|In der Liste klicken|Clicca nella lista|Clique na lista
Enlever|Remove|Quitar|Entfernen|Rimuovi|Remover
{0} (suite)|{0} (continued)|{0} (cont.)|{0} (Forts.)|{0} (seguito)|{0} (cont.)
Place la tête de lecture au milieu de {0} pour la couper.|Put the playhead in the middle of {0} to cut it.|Pon el cabezal en medio de {0} para cortarla.|Setze den Abspielkopf in die Mitte von {0}, um sie zu schneiden.|Metti la testina in mezzo a {0} per tagliarla.|Coloque o cursor no meio de {0} para cortá-la.
{0} est coupée en deux.|{0} is cut in two.|{0} está cortada en dos.|{0} ist geteilt.|{0} è tagliata in due.|{0} foi cortada em duas.
Flash allumé|Flash on|Flash encendido|Blitz an|Flash acceso|Flash ligado
Secousse|Shake|Sacudida|Erschütterung|Scossa|Tremor
Regarde {0}|Looks at {0}|Mira a {0}|Schaut auf {0}|Guarda {0}|Olha para {0}
Ce que montre l’image|What the picture shows|Lo que muestra la imagen|Was das Bild zeigt|Cosa mostra l’immagine|O que a imagem mostra
Voir les caméras dans l’image|Show the cameras in the picture|Ver las cámaras en la imagen|Kameras im Bild zeigen|Mostra le camere nell’immagine|Mostrar as câmeras na imagem
Film|Film|Película|Film|Film|Filme
Vue libre|Free view|Vista libre|Freie Ansicht|Vista libera|Visão livre
Te promener dans la scène sans toucher aux caméras (V)|Move around the scene without touching the cameras (V)|Pasear por la escena sin tocar las cámaras (V)|Frei durch die Szene bewegen, ohne die Kameras zu verändern (V)|Muoviti nella scena senza toccare le camere (V)|Andar pela cena sem mexer nas câmeras (V)
Ce que montre le film|What the film shows|Lo que muestra la película|Was der Film zeigt|Cosa mostra il film|O que o filme mostra
Cacher les caméras dans l’image|Hide the cameras in the picture|Ocultar las cámaras en la imagen|Kameras im Bild ausblenden|Nascondi le camere nell’immagine|Ocultar as câmeras na imagem
Voir les caméras, leurs noms, leurs angles et leurs trajectoires|Show the cameras, their names, angles and paths|Ver las cámaras, sus nombres, ángulos y trayectorias|Kameras mit Namen, Winkeln und Fahrwegen zeigen|Mostra le camere, i nomi, gli angoli e le traiettorie|Mostrar as câmeras, seus nomes, ângulos e trajetórias
Sélection|Select|Selección|Auswahl|Selezione|Seleção
Cliquer dans l’image sur une voiture, un personnage ou un objet pour le choisir (S). Recliquer au même endroit : ce qui est derrière|Click a car, a character or an object in the picture to select it (S). Click the same spot again: whatever is behind|Haz clic en la imagen en un coche, un personaje o un objeto para elegirlo (S). Otro clic en el mismo sitio: lo que hay detrás|Im Bild ein Auto, eine Figur oder ein Objekt anklicken, um es auszuwählen (S). Nochmal an dieselbe Stelle klicken: was dahinter liegt|Clicca nell’immagine su un’auto, un personaggio o un oggetto per sceglierlo (S). Clicca di nuovo nello stesso punto: ciò che c’è dietro|Clique na imagem em um carro, personagem ou objeto para escolhê-lo (S). Clique de novo no mesmo lugar: o que está atrás
Point ici|Point here|Punto aquí|Punkt hier|Punto qui|Ponto aqui
Ajouter un point à la tête de lecture (P)|Add a point at the playhead (P)|Añadir un punto en el cabezal (P)|Punkt am Abspielkopf hinzufügen (P)|Aggiungi un punto alla testina (P)|Adicionar um ponto no cursor (P)
Terminer|Done|Terminar|Fertig|Fine|Concluir
Revenir au film (Échap)|Back to the film (Esc)|Volver a la película (Esc)|Zurück zum Film (Esc)|Torna al film (Esc)|Voltar ao filme (Esc)
{0} ici|{0} here|{0} aquí|{0} hierher|{0} qui|{0} aqui
Mettre la caméra choisie là d’où tu regardes|Put the selected camera at your viewpoint|Poner la cámara elegida desde donde miras|Gewählte Kamera an deinen Blickpunkt setzen|Metti la camera scelta nel tuo punto di vista|Pôr a câmera escolhida de onde você está olhando
Nouvelle caméra|New camera|Nueva cámara|Neue Kamera|Nuova camera|Nova câmera
Poser une caméra là d’où tu regardes|Place a camera at your viewpoint|Colocar una cámara desde donde miras|Kamera an deinem Blickpunkt platzieren|Posiziona una camera nel tuo punto di vista|Colocar uma câmera de onde você está olhando
Piloter|Fly|Pilotar|Steuern|Pilota|Pilotar
Te mettre à la place de cette caméra pour la déplacer|Take this camera’s place to move it|Ponerte en el lugar de esta cámara para moverla|Diese Kamera übernehmen, um sie zu bewegen|Mettiti al posto di questa camera per spostarla|Assumir o lugar desta câmera para movê-la
Mettre la lumière choisie là d’où tu regardes|Put the selected light at your viewpoint|Poner la luz elegida desde donde miras|Gewähltes Licht an deinen Blickpunkt setzen|Metti la luce scelta nel tuo punto di vista|Pôr a luz escolhida de onde você está olhando
Poser le VFX choisi sur ce que tu regardes, au milieu de l’image|Place the selected VFX on what you’re looking at, in the middle of the picture|Colocar el VFX elegido en lo que miras, en el centro de la imagen|Gewählten VFX auf das setzen, was du in der Bildmitte siehst|Posiziona il VFX scelto su ciò che guardi, al centro dell’immagine|Colocar o VFX escolhido no que você está olhando, no meio da imagem
se déplacer|move|moverse|bewegen|muoversi|mover-se
Se déplacer|Move around|Moverse|Bewegen|Muoversi|Mover-se
descendre, monter|down, up|bajar, subir|runter, hoch|giù, su|descer, subir
Descendre, monter|Down, up|Bajar, subir|Runter, hoch|Giù, su|Descer, subir
Glisser|Drag|Arrastrar|Ziehen|Trascina|Arrastar
regarder|look|mirar|umsehen|guardare|olhar
Molette|Wheel|Rueda|Mausrad|Rotellina|Roda
vitesse|speed|velocidad|Tempo|velocità|velocidade
Maj|Shift|Mayús|Umschalt|Maiusc|Shift
plus vite|faster|más rápido|schneller|più veloce|mais rápido
Tu déplaces {0}|You’re moving {0}|Estás moviendo {0}|Du bewegst {0}|Stai spostando {0}|Você está movendo {0}
Une caméra se pose là d’où tu regardes|A camera is placed at your viewpoint|Una cámara se coloca desde donde miras|Eine Kamera wird an deinem Blickpunkt platziert|Una camera si posiziona nel tuo punto di vista|Uma câmera é colocada de onde você está olhando
Caméras du film|Cameras in the film|Cámaras de la película|Kameras im Film|Camere del film|Câmeras do filme
Le sujet sera {0}, choisi dans « Dans le film ».|The subject will be {0}, chosen in “In the film”.|El sujeto será {0}, elegido en «En la película».|Das Motiv ist {0}, gewählt unter „Im Film“.|Il soggetto sarà {0}, scelto in «Nel film».|O sujeito será {0}, escolhido em “No filme”.
Pour filmer quelqu’un d’autre que toi, choisis-le d’abord dans « Dans le film ».|To film someone other than yourself, choose them first in “In the film”.|Para filmar a otra persona que no seas tú, elígela primero en «En la película».|Um jemand anderen als dich zu filmen, wähle ihn zuerst unter „Im Film“.|Per filmare qualcuno che non sei tu, sceglilo prima in «Nel film».|Para filmar alguém que não seja você, escolha primeiro em “No filme”.
Voir les caméras|Show the cameras|Ver las cámaras|Kameras zeigen|Mostra le camere|Mostrar as câmeras
à l’image|on screen|en imagen|im Bild|in onda|na imagem
Aucune : le film garde la caméra de l’enregistrement. Elle revient aussi entre deux caméras.|None: the film keeps the recording’s camera. It also comes back between two cameras.|Ninguna: la película usa la cámara de la grabación. También vuelve entre dos cámaras.|Keine: Der Film nutzt die Kamera der Aufnahme. Sie kommt auch zwischen zwei Kameras zurück.|Nessuna: il film tiene la camera della registrazione. Torna anche tra due camere.|Nenhuma: o filme mantém a câmera da gravação. Ela também volta entre duas câmeras.
Champ de vision|Field of view|Campo de visión|Sichtfeld|Campo visivo|Campo de visão
champ {0}|FOV {0}|campo {0}|Sichtfeld {0}|campo {0}|campo {0}
Rotation|Rotation|Rotación|Drehung|Rotazione|Rotação
Diaphragme|Aperture|Diafragma|Blende|Diaframma|Diafragma
Très flou à gauche, tout net à droite|Very blurry on the left, all sharp on the right|Muy borroso a la izquierda, todo nítido a la derecha|Links sehr unscharf, rechts alles scharf|Molto sfocato a sinistra, tutto nitido a destra|Muito desfocado à esquerda, tudo nítido à direita
Mise au point|Focus|Enfoque|Fokus|Messa a fuoco|Foco
La distance où l’image est nette|The distance at which the picture is sharp|La distancia a la que la imagen es nítida|Die Entfernung, in der das Bild scharf ist|La distanza a cui l’immagine è nitida|A distância em que a imagem fica nítida
Souplesse|Smoothness|Suavidad|Weichheit|Morbidezza|Suavidade
Gomme les petits à-coups de son sujet|Smooths out its subject’s small jolts|Suaviza los pequeños tirones de su sujeto|Glättet kleine Ruckler des Motivs|Smorza i piccoli scatti del soggetto|Suaviza os pequenos trancos do sujeito
Tremblement|Handheld shake|Temblor|Wackeln|Tremolio|Tremor
Transition|Transition|Transición|Übergang|Transizione|Transição
Le temps qu’elle met à se tourner|How long it takes to turn|El tiempo que tarda en girarse|Wie lange sie zum Drehen braucht|Il tempo che impiega a girarsi|O tempo que leva para se virar
d’un coup|instantly|de golpe|sofort|di colpo|de uma vez
Durée|Duration|Duración|Dauer|Durata|Duração
Intensité|Intensity|Intensidad|Intensität|Intensità|Intensidade
Arrive en|Fades in over|Entra en|Einblenden|Entra in|Entra em
Le temps que met l’image à apparaître|How long the picture takes to appear|El tiempo que tarda la imagen en aparecer|Wie lange das Bild zum Erscheinen braucht|Il tempo che l’immagine impiega ad apparire|O tempo que a imagem leva para aparecer
Repart en|Fades out over|Sale en|Ausblenden|Esce in|Sai em
Le temps que met l’image à disparaître|How long the picture takes to disappear|El tiempo que tarda la imagen en desaparecer|Wie lange das Bild zum Verschwinden braucht|Il tempo che l’immagine impiega a sparire|O tempo que a imagem leva para sumir
Vitesse|Speed|Velocidad|Tempo|Velocità|Velocidade
À quelle vitesse elle tourne|How fast it turns|A qué velocidad gira|Wie schnell sie kreist|A che velocità gira|A que velocidade ela gira
le sujet|the subject|el sujeto|das Motiv|il soggetto|o sujeito
son sujet|its subject|su sujeto|das Motiv|il suo soggetto|seu sujeito
ce qu’elle regarde|what it looks at|lo que mira|was sie ansieht|ciò che guarda|o que ela olha
Profondeur de champ|Depth of field|Profundidad de campo|Schärfentiefe|Profondità di campo|Profundidade de campo
Ce qui n’est pas à la distance de mise au point devient flou. Ça se voit dans le film, ou en pilotant la caméra.|Anything not at the focus distance becomes blurry. It shows in the film, or while flying the camera.|Lo que no está a la distancia de enfoque se ve borroso. Se nota en la película o al pilotar la cámara.|Alles außerhalb der Fokusentfernung wird unscharf. Zu sehen im Film oder beim Steuern der Kamera.|Ciò che non è alla distanza di messa a fuoco diventa sfocato. Si vede nel film o pilotando la camera.|O que não está na distância de foco fica desfocado. Dá para ver no filme ou pilotando a câmera.
Suivre {0}|Follow {0}|Seguir {0}|{0} folgen|Segui {0}|Seguir {0}
La mise au point reste sur le sujet, où qu’il aille.|The focus stays on the subject, wherever it goes.|El enfoque se queda en el sujeto, vaya donde vaya.|Der Fokus bleibt auf dem Motiv, wohin es auch geht.|La messa a fuoco resta sul soggetto, ovunque vada.|O foco fica no sujeito, aonde quer que ele vá.
Guide|Guide|Guía|Hilfe|Guida|Guia
Colore ce qui est net et voile ce qui est flou. Le guide n’est jamais dans le film.|Tints what is sharp and veils what is blurry. The guide is never in the film.|Colorea lo nítido y vela lo borroso. La guía nunca aparece en la película.|Färbt Scharfes ein und verschleiert Unscharfes. Die Hilfe ist nie im Film.|Colora ciò che è nitido e vela ciò che è sfocato. La guida non è mai nel film.|Colore o que está nítido e vela o que está desfocado. O guia nunca aparece no filme.
Accrochée à|Attached to|Enganchada a|Befestigt an|Agganciata a|Presa a
Rien|Nothing|Nada|Nichts|Niente|Nada
Elle bouge avec lui. Clique le nom pour en choisir un autre, la croix pour l’en détacher.|It moves with it. Click the name to choose another, the cross to detach it.|Se mueve con él. Haz clic en el nombre para elegir otro, en la cruz para soltarla.|Sie bewegt sich mit. Klicke auf den Namen, um ein anderes zu wählen, auf das Kreuz, um sie zu lösen.|Si muove con lui. Clicca il nome per sceglierne un altro, la croce per sganciarla.|Ela se move com ele. Clique no nome para escolher outro, no X para soltá-la.
Regarde|Looks at|Mira a|Schaut auf|Guarda|Olha para
Elle peut être accrochée à une voiture et garder quelqu’un d’autre dans l’image.|It can be attached to a car and keep someone else in frame.|Puede estar enganchada a un coche y mantener a otra persona en la imagen.|Sie kann an einem Auto befestigt sein und jemand anderen im Bild behalten.|Può essere agganciata a un’auto e tenere qualcun altro nell’inquadratura.|Pode estar presa a um carro e manter outra pessoa na imagem.
Son sujet n’est pas dans ce clip : ici, elle reste sur place.|Its subject is not in this clip: here it stays put.|Su sujeto no está en este clip: aquí se queda quieta.|Das Motiv ist nicht in diesem Clip: Hier bleibt sie stehen.|Il suo soggetto non è in questa clip: qui resta ferma.|Seu sujeito não está neste clipe: aqui ela fica parada.
Elle suit|It follows|Sigue|Folgt|Segue|Segue
Point {0}|Point {0}|Punto {0}|Punkt {0}|Punto {0}|Ponto {0}
Même place qu’avant|Same place as before|Mismo sitio que antes|Gleiche Stelle wie zuvor|Stesso posto di prima|Mesmo lugar de antes
Le remet à la place du point précédent. Entre les deux, la caméra ne bouge plus par rapport à son sujet : il ne reste que le zoom.|Puts it back where the previous point is. Between the two, the camera no longer moves relative to its subject: only the zoom remains.|Lo devuelve al lugar del punto anterior. Entre los dos, la cámara ya no se mueve respecto a su sujeto: solo queda el zoom.|Setzt ihn an die Stelle des vorherigen Punkts. Dazwischen bewegt sich die Kamera nicht mehr relativ zum Motiv: Nur der Zoom bleibt.|Lo riporta al posto del punto precedente. Tra i due la camera non si muove più rispetto al soggetto: resta solo lo zoom.|Coloca-o no lugar do ponto anterior. Entre os dois, a câmera não se move mais em relação ao sujeito: só resta o zoom.
Il faut au moins deux points : avance la tête de lecture, ajoute un point avec +, puis pilote la caméra jusqu’à sa nouvelle place.|At least two points are needed: move the playhead forward, add a point with +, then fly the camera to its new place.|Hacen falta al menos dos puntos: avanza el cabezal, añade un punto con + y pilota la cámara hasta su nuevo sitio.|Es braucht mindestens zwei Punkte: Abspielkopf vorrücken, mit + einen Punkt hinzufügen, dann die Kamera an ihre neue Stelle steuern.|Servono almeno due punti: avanza la testina, aggiungi un punto con +, poi pilota la camera fino al nuovo posto.|São necessários pelo menos dois pontos: avance o cursor, adicione um ponto com + e pilote a câmera até o novo lugar.
En allure fluide, la caméra démarre et s’arrête doucement au premier et au dernier point.|With fluid motion, the camera starts and stops gently at the first and last points.|Con ritmo fluido, la cámara arranca y se detiene suavemente en el primer y el último punto.|Bei fließender Bewegung startet und stoppt die Kamera sanft am ersten und letzten Punkt.|Con andamento fluido, la camera parte e si ferma dolcemente al primo e all’ultimo punto.|No ritmo fluido, a câmera começa e para suavemente no primeiro e no último ponto.
Fondu|Fade|Fundido|Blende|Dissolvenza|Fade
L’image apparaît au début du plan de cette caméra et disparaît à la fin. À zéro, la coupe reste franche.|The picture fades in at the start of this camera’s shot and out at the end. At zero, the cut stays hard.|La imagen aparece al principio del plano de esta cámara y desaparece al final. A cero, el corte es seco.|Das Bild blendet am Anfang der Einstellung ein und am Ende aus. Bei null bleibt der Schnitt hart.|L’immagine appare all’inizio dell’inquadratura di questa camera e sparisce alla fine. A zero, il taglio resta netto.|A imagem aparece no início do plano desta câmera e some no fim. Em zero, o corte continua seco.
Noir|Black|Negro|Schwarz|Nero|Preto
Blanc|White|Blanco|Weiß|Bianco|Branco
Flash de téléphone|Phone flash|Flash de móvil|Handy-Blitz|Flash del telefono|Flash de celular
Fixé à la caméra, il éclaire ce qu’elle filme pendant tout son plan. Pour l’allumer sur un passage seulement, coupe la caméra.|Mounted on the camera, it lights what it films for its whole shot. To light only part of it, cut the camera.|Fijado a la cámara, ilumina lo que filma durante todo su plano. Para encenderlo solo en una parte, corta la cámara.|An der Kamera befestigt, beleuchtet er die ganze Einstellung. Für nur einen Teil davon schneide die Kamera.|Fissato alla camera, illumina ciò che filma per tutta l’inquadratura. Per accenderlo solo in un tratto, taglia la camera.|Fixado na câmera, ilumina o que ela filma durante todo o plano. Para acendê-lo só em um trecho, corte a câmera.
Retirer (Suppr)|Remove (Del)|Quitar (Supr)|Entfernen (Entf)|Rimuovi (Canc)|Remover (Del)
Terminer le déplacement|Finish moving|Terminar el movimiento|Bewegung beenden|Termina lo spostamento|Concluir o movimento
Te mettre à sa place pour la déplacer|Take its place to move it|Ponerte en su lugar para moverla|Ihren Platz einnehmen, um sie zu bewegen|Mettiti al suo posto per spostarla|Assumir o lugar dela para movê-la
Pour un travelling : avance la tête de lecture, ajoute un point avec +, puis pilote la caméra jusqu’à sa nouvelle place.|For a tracking shot: move the playhead forward, add a point with +, then fly the camera to its new place.|Para un travelling: avanza el cabezal, añade un punto con + y pilota la cámara hasta su nuevo sitio.|Für eine Kamerafahrt: Abspielkopf vorrücken, mit + einen Punkt hinzufügen, dann die Kamera an ihre neue Stelle steuern.|Per una carrellata: avanza la testina, aggiungi un punto con +, poi pilota la camera fino al nuovo posto.|Para um travelling: avance o cursor, adicione um ponto com + e pilote a câmera até o novo lugar.
Objectif|Lens|Objetivo|Objektiv|Obiettivo|Lente
Courbe|Curve|Curva|Kurve|Curva|Curva
Effets|Effects|Efectos|Effekte|Effetti|Efeitos
Secousses|Shakes|Sacudidas|Erschütterungen|Scosse|Tremores
À la tête de lecture|At the playhead|En el cabezal|Am Abspielkopf|Alla testina|No cursor
Ici|Here|Aquí|Hier|Qui|Aqui
Une secousse fait trembler la caméra d’un coup, quand un véhicule la frôle par exemple. Tu peux aussi la glisser sur la piste de la caméra.|A shake jolts the camera, when a vehicle brushes past it for instance. You can also drag it on the camera track.|Una sacudida hace temblar la cámara de golpe, por ejemplo cuando un vehículo la roza. También puedes arrastrarla en la pista de la cámara.|Eine Erschütterung lässt die Kamera kurz wackeln, etwa wenn ein Fahrzeug knapp vorbeifährt. Du kannst sie auch auf der Kameraspur verschieben.|Una scossa fa tremare di colpo la camera, per esempio quando un veicolo la sfiora. Puoi anche trascinarla sulla traccia della camera.|Um tremor sacode a câmera de repente, quando um veículo passa raspando, por exemplo. Você também pode arrastá-lo na faixa da câmera.
Aller à cet instant|Go to this moment|Ir a este instante|Zu diesem Moment|Vai a questo istante|Ir para este instante
Retirer|Remove|Quitar|Entfernen|Rimuovi|Remover
Place la tête de lecture dans le plan de cette caméra : ça se pose là.|Put the playhead within this camera’s shot: it goes there.|Pon el cabezal dentro del plano de esta cámara: se coloca ahí.|Setze den Abspielkopf in die Einstellung dieser Kamera: Dort wird es platziert.|Metti la testina nell’inquadratura di questa camera: va lì.|Coloque o cursor dentro do plano desta câmera: entra ali.
Il y en a déjà une ici : avance la tête de lecture.|There’s already one here: move the playhead forward.|Ya hay una aquí: avanza el cabezal.|Hier ist schon eine: Rücke den Abspielkopf vor.|Qui ce n’è già una: avanza la testina.|Já existe uma aqui: avance o cursor.
Secousse posée : lis le passage pour la voir.|Shake placed: play this part to see it.|Sacudida colocada: reproduce ese momento para verla.|Erschütterung gesetzt: Spiele die Stelle ab, um sie zu sehen.|Scossa posizionata: riproduci il passaggio per vederla.|Tremor colocado: reproduza o trecho para vê-lo.
Filmer|Film it|Filmar|Filmen|Filma|Filmar
Nouvelle caméra : {0}|New camera: {0}|Nueva cámara: {0}|Neue Kamera: {0}|Nuova camera: {0}|Nova câmera: {0}
{0} le regarde|{0} looks at it|{0} lo mira|{0} schaut hin|{0} lo guarda|{0} olha para ele
{0} recouvre {1}. Ctrl+Z pour revenir.|{0} covers {1}. Ctrl+Z to undo.|{0} cubre {1}. Ctrl+Z para deshacer.|{0} überdeckt {1}. Strg+Z macht es rückgängig.|{0} copre {1}. Ctrl+Z per annullare.|{0} cobre {1}. Ctrl+Z para desfazer.
Fluide|Fluid|Fluido|Fließend|Fluido|Fluido
Passe par les points sans jamais s’arrêter|Goes through the points without ever stopping|Pasa por los puntos sin detenerse nunca|Läuft ohne Halt durch alle Punkte|Passa per i punti senza mai fermarsi|Passa pelos pontos sem nunca parar
Linéaire|Linear|Lineal|Linear|Lineare|Linear
Toujours à la même vitesse|Always at the same speed|Siempre a la misma velocidad|Immer gleich schnell|Sempre alla stessa velocità|Sempre na mesma velocidade
Doux|Smooth|Suave|Sanft|Morbido|Suave
Démarre et s’arrête en douceur|Starts and stops gently|Arranca y se detiene con suavidad|Startet und stoppt sanft|Parte e si ferma dolcemente|Começa e para suavemente
Départ doux|Soft start|Inicio suave|Sanfter Start|Partenza dolce|Início suave
Prend de la vitesse, arrive lancé|Gains speed, arrives fast|Gana velocidad y llega lanzado|Wird schneller, kommt mit Schwung an|Prende velocità, arriva lanciato|Ganha velocidade, chega rápido
Arrivée douce|Soft landing|Final suave|Sanftes Ende|Arrivo dolce|Chegada suave
Part lancé, se pose en douceur|Starts fast, settles gently|Sale lanzado y se posa con suavidad|Startet mit Schwung, landet sanft|Parte lanciato, si posa dolcemente|Sai rápido, pousa suavemente
Appuyé|Strong|Marcado|Betont|Marcato|Marcado
Très lent aux deux bouts, très vite au milieu|Very slow at both ends, very fast in the middle|Muy lento en los extremos, muy rápido en medio|An beiden Enden sehr langsam, in der Mitte sehr schnell|Molto lento agli estremi, molto veloce al centro|Muito lento nas pontas, muito rápido no meio
Départ vif|Sharp start|Inicio rápido|Schneller Start|Partenza rapida|Início rápido
Part d’un coup, puis ralentit longtemps|Takes off at once, then slows down for a long time|Sale de golpe y frena poco a poco|Startet sofort und bremst dann lange ab|Parte di colpo, poi rallenta a lungo|Sai de uma vez e desacelera aos poucos
Élan|Wind-up|Impulso|Anlauf|Rincorsa|Impulso
Recule un peu avant de partir|Moves back a little before going|Retrocede un poco antes de salir|Geht vor dem Start etwas zurück|Arretra un po’ prima di partire|Recua um pouco antes de sair
Dépasse|Overshoot|Rebasa|Overshoot|Oltrepassa|Ultrapassa
Va un peu trop loin, puis revient|Goes a little too far, then comes back|Va un poco más allá y vuelve|Schießt etwas über das Ziel hinaus und kehrt zurück|Va un po’ troppo oltre, poi torna|Vai um pouco além e volta
Même allure entre tous les points.|Same curve between all points.|Mismo ritmo entre todos los puntos.|Gleicher Verlauf zwischen allen Punkten.|Stesso andamento tra tutti i punti.|Mesmo ritmo entre todos os pontos.
Arrivée|End|Llegada|Ende|Arrivo|Chegada
Départ|Start|Salida|Start|Partenza|Saída
Du point {0} au point {1}|From point {0} to point {1}|Del punto {0} al punto {1}|Von Punkt {0} zu Punkt {1}|Dal punto {0} al punto {1}|Do ponto {0} ao ponto {1}
D’un point à l’autre|From one point to the next|De un punto a otro|Von Punkt zu Punkt|Da un punto all’altro|De um ponto a outro
Comment on va d’un point au suivant. Le passage réglé est celui où est la tête de lecture. Choisis une allure, ou tire les deux ronds : celui qui tient au bas règle le départ, celui qui tient au haut l’arrivée. Plus la courbe est raide, plus ça va vite.|How to get from one point to the next. The part being set is the one under the playhead. Pick a curve, or drag the two circles: the one attached at the bottom sets the start, the one at the top sets the end. The steeper the curve, the faster it goes.|Cómo se va de un punto al siguiente. Se ajusta el tramo donde está el cabezal. Elige un ritmo o arrastra los dos círculos: el de abajo ajusta la salida, el de arriba la llegada. Cuanto más empinada la curva, más rápido va.|Wie es von einem Punkt zum nächsten geht. Eingestellt wird die Strecke unter dem Abspielkopf. Wähle einen Verlauf oder ziehe die beiden Kreise: Der untere regelt den Start, der obere das Ende. Je steiler die Kurve, desto schneller.|Come si va da un punto al successivo. Si regola il tratto dove si trova la testina. Scegli un andamento o trascina i due cerchi: quello in basso regola la partenza, quello in alto l’arrivo. Più la curva è ripida, più va veloce.|Como se vai de um ponto ao seguinte. O trecho ajustado é o que está sob o cursor. Escolha um ritmo ou arraste os dois círculos: o de baixo ajusta a saída, o de cima a chegada. Quanto mais inclinada a curva, mais rápido.
Partout|Everywhere|En todos|Überall|Ovunque|Em todos
La même allure entre tous les points|The same curve between all points|El mismo ritmo entre todos los puntos|Derselbe Verlauf zwischen allen Punkten|Lo stesso andamento tra tutti i punti|O mesmo ritmo entre todos os pontos
À toi|Custom|A tu gusto|Eigene|La tua|A sua
Dessine la tienne|Draw your own|Dibuja la tuya|Zeichne deine eigene|Disegna la tua|Desenhe a sua
Du départ, en bas à gauche, à l’arrivée, en haut à droite|From the start, bottom left, to the end, top right|De la salida, abajo a la izquierda, a la llegada, arriba a la derecha|Vom Start unten links bis zum Ende oben rechts|Dalla partenza, in basso a sinistra, all’arrivo, in alto a destra|Da saída, embaixo à esquerda, à chegada, no alto à direita
Les quatre nombres de la courbe|The four numbers of the curve|Los cuatro números de la curva|Die vier Zahlen der Kurve|I quattro numeri della curva|Os quatro números da curva
Tu peux coller ici les quatre nombres d’un cubic-bezier|You can paste the four numbers of a cubic-bezier here|Puedes pegar aquí los cuatro números de un cubic-bezier|Hier kannst du die vier Zahlen eines cubic-bezier einfügen|Puoi incollare qui i quattro numeri di un cubic-bezier|Você pode colar aqui os quatro números de um cubic-bezier
Il faut quatre nombres, par exemple 0.42, 0, 0.58, 1.|Four numbers are needed, for example 0.42, 0, 0.58, 1.|Hacen falta cuatro números, por ejemplo 0.42, 0, 0.58, 1.|Es braucht vier Zahlen, zum Beispiel 0.42, 0, 0.58, 1.|Servono quattro numeri, per esempio 0.42, 0, 0.58, 1.|São necessários quatro números, por exemplo 0.42, 0, 0.58, 1.
Clips|Clips|Clips|Clips|Clip|Clipes
Musique|Music|Música|Musik|Musica|Música
Pistes ajoutées|Added tracks|Pistas añadidas|Zusatzspuren|Tracce aggiunte|Faixas adicionadas
Caméras|Cameras|Cámaras|Kameras|Camere|Câmeras
Lumières|Lights|Luces|Lichter|Luci|Luzes
Key Lento|Key Lento|Key Lento|Key Lento|Key Lento|Key Lento
Euphorique|Euphoric|Eufórico|Euphorisch|Euforico|Eufórico
Gélatino-argentique classique|Classic silver gelatin|Gelatina de plata clásica|Klassische Silbergelatine|Gelatina d’argento classica|Gelatina de prata clássica
Sélénium|Selenium|Selenio|Selen|Selenio|Selênio
Je l’ai en vinyle|I have it on vinyl|Lo tengo en vinilo|Hab ich auf Vinyl|Ce l’ho in vinile|Tenho em vinil
Pixel art|Pixel art|Pixel art|Pixel-Art|Pixel art|Pixel art
Délavé|Washed out|Desteñido|Ausgewaschen|Sbiadito|Desbotado
À l’ancienne|Old school|A la antigua|Alte Schule|Vecchia scuola|À moda antiga
Horreur amateur|Amateur horror|Terror amateur|Amateur-Horror|Horror amatoriale|Terror amador
Nostalgie|Nostalgia|Nostalgia|Nostalgie|Nostalgia|Nostalgia
Nouvelle génération|New generation|Nueva generación|Neue Generation|Nuova generazione|Nova geração
Univers cartoon|Cartoon world|Mundo de dibujos|Cartoon-Welt|Mondo cartoon|Mundo cartoon
Filtres|Filters|Filtros|Filter|Filtri|Filtros
Exposition|Exposure|Exposición|Belichtung|Esposizione|Exposição
Sombre|Dark|Oscuro|Dunkel|Scuro|Escuro
Clair|Light|Claro|Hell|Chiaro|Claro
Contraste|Contrast|Contraste|Kontrast|Contrasto|Contraste
Fort|Strong|Fuerte|Stark|Forte|Forte
Gamma|Gamma|Gamma|Gamma|Gamma|Gama
Dense|Dense|Denso|Dicht|Denso|Denso
Léger|Light|Ligero|Leicht|Leggero|Leve
Hautes lumières|Highlights|Altas luces|Lichter (hell)|Alte luci|Realces
Retenues|Held back|Contenidas|Gedämpft|Contenute|Contidos
Poussées|Boosted|Realzadas|Angehoben|Spinte|Reforçados
Ombres|Shadows|Sombras|Schatten|Ombre|Sombras
Bouchées|Crushed|Cerradas|Zugelaufen|Chiuse|Fechadas
Ouvertes|Lifted|Abiertas|Aufgehellt|Aperte|Abertas
Ternes|Dull|Apagados|Matt|Spente|Opacas
Vives|Vivid|Vivos|Kräftig|Vivaci|Vivas
Température|Temperature|Temperatura|Temperatur|Temperatura|Temperatura
Froid|Cold|Frío|Kalt|Freddo|Frio
Chaud|Warm|Cálido|Warm|Caldo|Quente
Teinte|Hue|Tono|Farbton|Tinta|Matiz
Vert|Green|Verde|Grün|Verde|Verde
Magenta|Magenta|Magenta|Magenta|Magenta|Magenta
Flou lumineux|Bloom|Resplandor|Leuchten|Bagliore|Brilho difuso
Sans|None|Sin|Ohne|Senza|Sem
Image|Picture|Imagen|Bild|Immagine|Imagem
Grain|Grain|Grano|Körnung|Grana|Granulação
Vignette|Vignette|Viñeta|Vignette|Vignettatura|Vinheta
Netteté|Sharpness|Nitidez|Schärfe|Nitidezza|Nitidez
Aberration chromatique|Chromatic aberration|Aberración cromática|Chromatische Aberration|Aberrazione cromatica|Aberração cromática
Lueur rouge|Red glow|Resplandor rojo|Rotes Leuchten|Bagliore rosso|Brilho vermelho
Isolation : rouge|Isolate: red|Aislar: rojo|Isolieren: Rot|Isola: rosso|Isolar: vermelho
Isolation : vert|Isolate: green|Aislar: verde|Isolieren: Grün|Isola: verde|Isolar: verde
Isolation : bleu|Isolate: blue|Aislar: azul|Isolieren: Blau|Isola: blu|Isolar: azul
Assourdi|Muffled|Amortiguado|Gedämpft|Ovattato|Abafado
Comme derrière un mur ou une portière fermée|As if behind a wall or a closed car door|Como detrás de una pared o una puerta cerrada|Wie hinter einer Wand oder geschlossenen Autotür|Come dietro un muro o una portiera chiusa|Como atrás de uma parede ou porta fechada
Sous l’eau|Underwater|Bajo el agua|Unter Wasser|Sott’acqua|Debaixo d’água
Étouffé, et qui ondule|Stifled, and wavering|Ahogado y ondulante|Dumpf und wabernd|Soffocato e ondeggiante|Abafado e ondulante
Au loin|Far away|A lo lejos|In der Ferne|In lontananza|Ao longe
Faible, sans graves, avec l’air autour|Faint, no bass, with air around it|Débil, sin graves, con aire alrededor|Leise, ohne Bässe, mit viel Raum|Debole, senza bassi, con l’aria intorno|Fraco, sem graves, com ar em volta
Téléphone|Phone|Teléfono|Telefon|Telefono|Telefone
Comme dans un combiné|As through a handset|Como por un auricular|Wie durch einen Hörer|Come in una cornetta|Como em um fone
Vieille radio|Old radio|Radio antigua|Altes Radio|Vecchia radio|Rádio antigo
Un petit poste qui sature|A small set that distorts|Una radio pequeña que satura|Ein kleines, übersteuertes Gerät|Un piccolo apparecchio che distorce|Um radinho que distorce
Écho|Echo|Eco|Echo|Eco|Eco
Se répète d’une oreille à l’autre|Repeats from one ear to the other|Se repite de un oído a otro|Wiederholt sich von Ohr zu Ohr|Si ripete da un orecchio all’altro|Repete de um ouvido ao outro
Grande salle|Large hall|Gran sala|Große Halle|Grande sala|Salão grande
Résonne comme dans un hangar|Echoes like in a hangar|Resuena como en un hangar|Hallt wie in einer Lagerhalle|Risuona come in un hangar|Ressoa como em um galpão
Basses|Bass|Graves|Bass|Bassi|Graves
Pousse les graves|Boosts the low end|Realza los graves|Hebt die Bässe an|Spinge i bassi|Reforça os graves
Quadrillage photo|Photo grid|Cuadrícula de foto|Fotoraster|Griglia foto|Grade de foto
Miroir|Mirror|Espejo|Spiegel|Specchio|Espelho
{0} est déjà posé ici : règle-le à droite.|{0} is already here: adjust it on the right.|{0} ya está aquí: ajústalo a la derecha.|{0} ist hier schon gesetzt: Stelle es rechts ein.|{0} è già qui: regolalo a destra.|{0} já está aqui: ajuste à direita.
La tête de lecture est à la fin du film : recule-la, l’effet commence où elle est.|The playhead is at the end of the film: move it back, the effect starts where it is.|El cabezal está al final de la película: retrocédelo, el efecto empieza donde esté.|Der Abspielkopf steht am Filmende: Bewege ihn zurück, der Effekt beginnt an seiner Position.|La testina è alla fine del film: portala indietro, l’effetto inizia da lì.|O cursor está no fim do filme: volte um pouco, o efeito começa onde ele estiver.
{0} posé à partir de la tête de lecture.|{0} placed from the playhead.|{0}: colocado desde el cabezal.|{0} ab dem Abspielkopf gesetzt.|{0}: posizionato dalla testina.|{0}: colocado a partir do cursor.
Effet|Effect|Efecto|Effekt|Effetto|Efeito
Place la tête de lecture au milieu de l’effet {0} pour le couper.|Put the playhead in the middle of the {0} effect to cut it.|Pon el cabezal en medio del efecto {0} para cortarlo.|Setze den Abspielkopf in die Mitte des Effekts {0}, um ihn zu schneiden.|Metti la testina in mezzo all’effetto {0} per tagliarlo.|Coloque o cursor no meio do efeito {0} para cortá-lo.
{0} est coupé en deux.|{0} is cut in two.|{0}: cortado en dos.|{0} ist geteilt.|{0}: tagliato in due.|{0}: cortado em dois.
Effet inconnu|Unknown effect|Efecto desconocido|Unbekannter Effekt|Effetto sconosciuto|Efeito desconhecido
Un effet commence à la tête de lecture|An effect starts at the playhead|Un efecto empieza en el cabezal|Ein Effekt beginnt am Abspielkopf|Un effetto inizia alla testina|Um efeito começa no cursor
Filtres du mode photo|Photo mode filters|Filtros del modo foto|Filter des Fotomodus|Filtri della modalità foto|Filtros do modo foto
Il s’entend sur le son des clips et sur la musique, dans l’éditeur comme dans la vidéo. Le panneau de droite permet de choisir l’un ou l’autre, de doser l’effet et de le faire arriver doucement.|You hear it on the clips’ sound and on the music, in the editor and in the video. The panel on the right lets you pick one or the other, set the amount and fade it in.|Se oye en el sonido de los clips y en la música, tanto en el editor como en el vídeo. El panel de la derecha permite elegir uno u otro, dosificar el efecto y hacerlo entrar poco a poco.|Er wirkt auf den Ton der Clips und auf die Musik, im Editor wie im Video. Rechts kannst du eins von beiden wählen, die Stärke einstellen und ihn sanft einblenden.|Si sente sull’audio delle clip e sulla musica, nell’editor come nel video. Il pannello a destra permette di scegliere l’uno o l’altra, dosare l’effetto e farlo entrare gradualmente.|Ouve-se no som dos clipes e na música, tanto no editor quanto no vídeo. O painel da direita permite escolher um ou outro, dosar o efeito e fazê-lo entrar aos poucos.
Sur tout le film|Over the whole film|En toda la película|Auf den ganzen Film|Su tutto il film|No filme inteiro
{0} à gauche, {1} à droite|{0} on the left, {1} on the right|{0} a la izquierda, {1} a la derecha|{0} links, {1} rechts|{0} a sinistra, {1} a destra|{0} à esquerda, {1} à direita
Sur|On|En|Auf|Su|Em
Les clips|The clips|Los clips|Die Clips|Le clip|Os clipes
La musique|The music|La música|Die Musik|La musica|A música
Normale|Normal|Normal|Normal|Normale|Normal
Haute|High|Alta|Hoch|Alta|Alta
Maximale|Maximum|Máxima|Maximal|Massima|Máxima
Le film est vide : ajoute d’abord un clip à la table de montage.|The film is empty: add a clip to the timeline first.|La película está vacía: añade primero un clip a la línea de tiempo.|Der Film ist leer: Füge der Zeitleiste zuerst einen Clip hinzu.|Il film è vuoto: aggiungi prima una clip alla timeline.|O filme está vazio: adicione primeiro um clipe à linha do tempo.
Un clip du film est introuvable : retire-le avant de rendre la vidéo.|A clip in the film is missing: remove it before rendering the video.|Falta un clip de la película: quítalo antes de renderizar el vídeo.|Ein Clip im Film fehlt: Entferne ihn, bevor du das Video renderst.|Una clip del film manca: rimuovila prima di renderizzare il video.|Um clipe do filme não foi encontrado: remova-o antes de renderizar o vídeo.
#0 Go|#0 GB|#0 GB|#0 GB|#0 GB|#0 GB
#0 Mo|#0 MB|#0 MB|#0 MB|#0 MB|#0 MB
#0 min #1 s|#0 min #1 s|#0 min #1 s|#0 min #1 s|#0 min #1 s|#0 min #1 s
#0 min|#0 min|#0 min|#0 min|#0 min|#0 min
#0 min #1|#0 min #1|#0 min #1|#0 min #1|#0 min #1|#0 min #1
#0 h #1|#0:#1|#0:#1|#0:#1|#0:#1|#0:#1
Revenir au montage (Échap)|Back to editing (Esc)|Volver al montaje (Esc)|Zurück zum Schnitt (Esc)|Torna al montaggio (Esc)|Voltar à edição (Esc)
Revenir au montage|Back to editing|Volver al montaje|Zurück zum Schnitt|Torna al montaggio|Voltar à edição
Nom de la vidéo|Video name|Nombre del vídeo|Name des Videos|Nome del video|Nome do vídeo
Changer de dossier {0}|Change folder {0}|Cambiar de carpeta {0}|Ordner ändern {0}|Cambia cartella {0}|Mudar de pasta {0}
Changer|Change|Cambiar|Ändern|Cambia|Mudar
Vidéos|Videos|Vídeos|Videos|Video|Vídeos
Résolution|Resolution|Resolución|Auflösung|Risoluzione|Resolução
Vidéo sur le côté|Sideways video|Vídeo de lado|Video auf der Seite|Video di lato|Vídeo de lado
Pour TikTok, les Shorts et les Reels : l’image est tournée d’un quart de tour et remplit tout l’écran du téléphone. On la regarde en le couchant sur sa gauche. Un film en 16:9 y tient sans aucune bande noire.|For TikTok, Shorts and Reels: the picture is turned by a quarter turn and fills the whole phone screen. You watch it with the phone lying on its left side. A 16:9 film fits with no black bars.|Para TikTok, Shorts y Reels: la imagen se gira un cuarto de vuelta y llena toda la pantalla del móvil. Se ve con el teléfono tumbado sobre su lado izquierdo. Una película en 16:9 cabe sin bandas negras.|Für TikTok, Shorts und Reels: Das Bild wird um 90° gedreht und füllt den ganzen Handybildschirm. Man schaut es mit dem Handy auf der linken Seite liegend. Ein 16:9-Film passt ohne schwarze Balken.|Per TikTok, Shorts e Reels: l’immagine è ruotata di un quarto di giro e riempie tutto lo schermo del telefono. Si guarda con il telefono coricato sul lato sinistro. Un film in 16:9 ci sta senza bande nere.|Para TikTok, Shorts e Reels: a imagem é girada um quarto de volta e preenche toda a tela do celular. Assiste-se com o celular deitado sobre o lado esquerdo. Um filme em 16:9 cabe sem faixas pretas.
Images par seconde|Frames per second|Imágenes por segundo|Bilder pro Sekunde|Fotogrammi al secondo|Quadros por segundo
Qualité|Quality|Calidad|Qualität|Qualità|Qualidade
Haute laisse à chaque image le temps de se poser et garde plus de détails dans la nuit, la fumée et les mouvements rapides. Le rendu est un peu plus long, le fichier deux fois plus lourd. Maximale sert surtout avec le flou de mouvement : encore plus d’instants, pour une roue vue de près ou ce qui frôle la caméra. Dans tous les cas le DLSS et les images générées sont coupés : chaque image vient entièrement du jeu.|High gives each frame time to settle and keeps more detail at night, in smoke and in fast motion. The render takes a little longer and the file is twice as big. Maximum is mostly useful with motion blur: even more instants, for a wheel seen up close or anything brushing past the camera. In every case DLSS and generated frames are turned off: each frame comes entirely from the game.|Alta da a cada imagen tiempo para asentarse y conserva más detalle de noche, en el humo y en los movimientos rápidos. El renderizado tarda algo más y el archivo pesa el doble. Máxima sirve sobre todo con el desenfoque de movimiento: aún más instantes, para una rueda de cerca o lo que roza la cámara. En todos los casos se desactivan el DLSS y las imágenes generadas: cada imagen viene por completo del juego.|Hoch lässt jedem Bild Zeit, sich zu setzen, und behält mehr Details bei Nacht, im Rauch und bei schnellen Bewegungen. Das Rendern dauert etwas länger, die Datei wird doppelt so groß. Maximal lohnt sich vor allem mit Bewegungsunschärfe: noch mehr Momente, etwa für ein Rad aus der Nähe oder alles, was dicht an der Kamera vorbeizieht. DLSS und generierte Bilder sind immer aus: Jedes Bild stammt vollständig aus dem Spiel.|Alta lascia a ogni immagine il tempo di assestarsi e conserva più dettagli di notte, nel fumo e nei movimenti rapidi. Il rendering dura un po’ di più, il file pesa il doppio. Massima serve soprattutto con la sfocatura di movimento: ancora più istanti, per una ruota vista da vicino o ciò che sfiora la camera. In ogni caso il DLSS e i fotogrammi generati sono disattivati: ogni immagine viene interamente dal gioco.|Alta dá a cada quadro tempo para se estabilizar e mantém mais detalhes à noite, na fumaça e nos movimentos rápidos. A renderização demora um pouco mais e o arquivo fica com o dobro do tamanho. Máxima serve principalmente com o desfoque de movimento: ainda mais instantes, para uma roda vista de perto ou o que passa raspando pela câmera. Em todos os casos, o DLSS e os quadros gerados são desativados: cada quadro vem inteiramente do jogo.
Flou de mouvement|Motion blur|Desenfoque de movimiento|Bewegungsunschärfe|Sfocatura di movimento|Desfoque de movimento
Ce qui bouge laisse une traînée, comme devant une vraie caméra. Rien n’est étalé après coup : le jeu calcule beaucoup d’instants pour chaque image, et la vidéo en montre la moyenne.|Anything moving leaves a trail, as with a real camera. Nothing is smeared afterwards: the game computes many instants for each frame, and the video shows their average.|Lo que se mueve deja una estela, como con una cámara real. Nada se difumina después: el juego calcula muchos instantes para cada imagen y el vídeo muestra su media.|Was sich bewegt, zieht eine Spur wie bei einer echten Kamera. Nichts wird nachträglich verwischt: Das Spiel berechnet viele Momente pro Bild, und das Video zeigt ihren Durchschnitt.|Ciò che si muove lascia una scia, come con una vera camera. Niente viene spalmato dopo: il gioco calcola molti istanti per ogni immagine e il video ne mostra la media.|O que se move deixa um rastro, como em uma câmera de verdade. Nada é borrado depois: o jogo calcula muitos instantes para cada quadro, e o vídeo mostra a média.
Échantillons|Samples|Muestras|Samples|Campioni|Amostras
Échantillons par image du flou de mouvement|Motion blur samples per frame|Muestras por imagen del desenfoque de movimiento|Samples pro Bild der Bewegungsunschärfe|Campioni per fotogramma della sfocatura di movimento|Amostras por quadro do desfoque de movimento
Combien d’images du jeu sont fondues dans chaque image de la vidéo. Plus il y en a, plus la traînée est lisse, et plus le rendu est long. Le maximum dépend de l’angle et des images par seconde : au-delà, l’image ne changerait plus. Changer de qualité remet le nombre conseillé.|How many game frames are blended into each video frame. The more there are, the smoother the trail and the longer the render. The maximum depends on the angle and the frames per second: beyond it, the picture would no longer change. Changing the quality restores the recommended number.|Cuántas imágenes del juego se funden en cada imagen del vídeo. Cuantas más haya, más suave es la estela y más largo el renderizado. El máximo depende del ángulo y de las imágenes por segundo: más allá, la imagen ya no cambiaría. Cambiar la calidad restaura el número recomendado.|Wie viele Bilder des Spiels in jedes Bild des Videos einfließen. Je mehr, desto glatter die Spur und desto länger das Rendern. Das Maximum hängt vom Winkel und von den Bildern pro Sekunde ab: Darüber würde sich das Bild nicht mehr ändern. Ein Wechsel der Qualität stellt die empfohlene Zahl wieder her.|Quanti fotogrammi del gioco si fondono in ogni fotogramma del video. Più sono, più la scia è morbida e più il rendering è lungo. Il massimo dipende dall’angolo e dai fotogrammi al secondo: oltre, l’immagine non cambierebbe più. Cambiare la qualità ripristina il numero consigliato.|Quantos quadros do jogo são misturados em cada quadro do vídeo. Quanto mais houver, mais suave é o rastro e mais longa a renderização. O máximo depende do ângulo e dos quadros por segundo: além disso, a imagem não mudaria mais. Mudar a qualidade restaura o número recomendado.
Réglé tout seul : #0 suffisent ici. Avec un angle plus grand ou moins d’images par seconde, tu pourras en mettre plus.|Set automatically: #0 is enough here. With a larger angle or fewer frames per second, you can use more.|Ajuste automático: aquí bastan #0. Con un ángulo mayor o menos imágenes por segundo, podrás poner más.|Automatisch eingestellt: #0 reichen hier. Mit einem größeren Winkel oder weniger Bildern pro Sekunde kannst du mehr nehmen.|Impostato da solo: qui ne bastano #0. Con un angolo più grande o meno fotogrammi al secondo potrai usarne di più.|Ajustado automaticamente: #0 bastam aqui. Com um ângulo maior ou menos quadros por segundo, você poderá usar mais.
Angle d’obturateur|Shutter angle|Ángulo de obturación|Verschlusswinkel|Angolo dell’otturatore|Ângulo do obturador
Angle d’obturateur du flou de mouvement|Motion blur shutter angle|Ángulo de obturación del desenfoque de movimiento|Verschlusswinkel der Bewegungsunschärfe|Angolo dell’otturatore della sfocatura di movimento|Ângulo do obturador do desfoque de movimento
Plus il est grand, plus la traînée est longue. 180° : le flou du cinéma. 0° : pas de flou. 360° : l’obturateur ne se ferme jamais.|The larger it is, the longer the trail. 180°: cinema blur. 0°: no blur. 360°: the shutter never closes.|Cuanto mayor es, más larga es la estela. 180°: el desenfoque del cine. 0°: sin desenfoque. 360°: el obturador nunca se cierra.|Je größer, desto länger die Spur. 180°: Kino-Unschärfe. 0°: keine Unschärfe. 360°: Der Verschluss schließt nie.|Più è grande, più la scia è lunga. 180°: la sfocatura del cinema. 0°: nessuna sfocatura. 360°: l’otturatore non si chiude mai.|Quanto maior, mais longo o rastro. 180°: o desfoque do cinema. 0°: sem desfoque. 360°: o obturador nunca se fecha.
Ton ancien réglage est gardé : la traînée est plus longue qu’à 360°. Bouger le curseur le remplace.|Your old setting is kept: the trail is longer than at 360°. Moving the slider replaces it.|Se conserva tu ajuste anterior: la estela es más larga que a 360°. Mover el control lo reemplaza.|Deine alte Einstellung bleibt: Die Spur ist länger als bei 360°. Den Regler zu bewegen ersetzt sie.|La tua vecchia impostazione resta: la scia è più lunga che a 360°. Spostare il cursore la sostituisce.|Seu ajuste antigo foi mantido: o rastro é mais longo que em 360°. Mover o controle o substitui.
DLSS 5|DLSS 5|DLSS 5|DLSS 5|DLSS 5|DLSS 5
L’intelligence artificielle de NVIDIA redessine la lumière, la peau, les cheveux et les matières. ViceCut l’allume pour le rendu, puis remet ton choix du menu F10. Il faut une carte RTX et les fichiers du DLSS 5 installés dans Tequila.|NVIDIA’s AI redraws light, skin, hair and materials. ViceCut turns it on for the render, then restores your choice from the F10 menu. You need an RTX card and the DLSS 5 files installed in Tequila.|La inteligencia artificial de NVIDIA redibuja la luz, la piel, el pelo y los materiales. ViceCut la activa para el renderizado y luego restaura tu elección del menú F10. Hace falta una tarjeta RTX y los archivos del DLSS 5 instalados en Tequila.|NVIDIAs KI zeichnet Licht, Haut, Haare und Materialien neu. ViceCut schaltet sie fürs Rendern ein und stellt danach deine Wahl aus dem F10-Menü wieder her. Du brauchst eine RTX-Karte und die in Tequila installierten DLSS-5-Dateien.|L’intelligenza artificiale di NVIDIA ridisegna luce, pelle, capelli e materiali. ViceCut la accende per il rendering, poi ripristina la tua scelta del menu F10. Servono una scheda RTX e i file del DLSS 5 installati in Tequila.|A inteligência artificial da NVIDIA redesenha a luz, a pele, o cabelo e os materiais. O ViceCut a liga para a renderização e depois restaura sua escolha do menu F10. É preciso uma placa RTX e os arquivos do DLSS 5 instalados no Tequila.
Intensité du DLSS 5|DLSS 5 intensity|Intensidad del DLSS 5|DLSS-5-Intensität|Intensità del DLSS 5|Intensidade do DLSS 5
La force de ce que le DLSS 5 change. 100 % : tout ce qu’il propose. Plus bas, l’image reste plus proche du jeu.|How strongly DLSS 5 changes the picture. 100%: everything it suggests. Lower, the picture stays closer to the game.|La fuerza de lo que cambia el DLSS 5. 100 %: todo lo que propone. Más bajo, la imagen queda más cerca del juego.|Wie stark DLSS 5 das Bild verändert. 100 %: alles, was es vorschlägt. Niedriger bleibt das Bild näher am Spiel.|La forza di ciò che il DLSS 5 cambia. 100 %: tutto ciò che propone. Più in basso, l’immagine resta più vicina al gioco.|A força do que o DLSS 5 muda. 100 %: tudo o que ele propõe. Mais baixo, a imagem fica mais próxima do jogo.
Compression|Compression|Compresión|Kompression|Compressione|Compressão
H.265 : plus léger à image égale. H.264 : se lit partout, même sur un vieil appareil.|H.265: smaller for the same picture. H.264: plays everywhere, even on an old device.|H.265: más ligero con la misma imagen. H.264: se reproduce en todas partes, incluso en un aparato antiguo.|H.265: kleiner bei gleichem Bild. H.264: läuft überall, auch auf alten Geräten.|H.265: più leggero a parità di immagine. H.264: si legge ovunque, anche su un vecchio dispositivo.|H.265: mais leve com a mesma imagem. H.264: roda em qualquer lugar, até em aparelhos antigos.
À cette taille et à cette cadence, seul le H.265 convient.|At this size and frame rate, only H.265 is suitable.|Con este tamaño y esta cadencia, solo el H.265 sirve.|Bei dieser Größe und Bildrate ist nur H.265 geeignet.|Con queste dimensioni e questa frequenza va bene solo l’H.265.|Neste tamanho e nesta taxa de quadros, só o H.265 serve.
Son du film|Film sound|Sonido de la película|Filmton|Audio del film|Som do filme
tournée sur le côté|turned sideways|girado de lado|auf die Seite gedreht|ruotato di lato|virado de lado
Ton écran est moins large que ce format : la vidéo est coupée en haut et en bas, elle garde #1 % de la hauteur du jeu.|Your screen is narrower than this format: the video is cropped at the top and bottom and keeps #1% of the game’s height.|Tu pantalla es menos ancha que este formato: el vídeo se recorta por arriba y por abajo y conserva el #1 % de la altura del juego.|Dein Bildschirm ist schmaler als dieses Format: Das Video wird oben und unten beschnitten und behält #1 % der Höhe des Spiels.|Il tuo schermo è meno largo di questo formato: il video è tagliato in alto e in basso e conserva il #1% dell’altezza del gioco.|Sua tela é menos larga que este formato: o vídeo é cortado em cima e embaixo e mantém #1% da altura do jogo.
{0}, composée de #1 images du jeu|{0}, built from #1 game frames|{0}, compuesta de #1 imágenes del juego|{0}, zusammengesetzt aus #1 Spielbildern|{0}, composta da #1 immagini del gioco|{0}, composta de #1 quadros do jogo
composée de #0 images du jeu|built from #0 game frames|compuesta de #0 imágenes del juego|zusammengesetzt aus #0 Spielbildern|composta da #0 immagini del gioco|composta de #0 quadros do jogo
Ton jeu tourne en {0}. Chaque image de la vidéo est faite de {1} images du jeu décalées d’une fraction de pixel : les détails sont vrais, rien n’est agrandi. {2}|Your game runs at {0}. Each video frame is made from {1} game frames shifted by a fraction of a pixel: the details are real, nothing is upscaled. {2}|Tu juego funciona a {0}. Cada imagen del vídeo se hace con {1} imágenes del juego desplazadas una fracción de píxel: los detalles son reales, nada se amplía. {2}|Dein Spiel läuft in {0}. Jedes Videobild entsteht aus {1} Spielbildern, die um Pixelbruchteile versetzt sind: Die Details sind echt, nichts wird hochskaliert. {2}|Il tuo gioco gira in {0}. Ogni immagine del video è fatta di {1} immagini del gioco spostate di una frazione di pixel: i dettagli sono veri, niente è ingrandito. {2}|Seu jogo roda em {0}. Cada quadro do vídeo é feito de {1} quadros do jogo deslocados por uma fração de pixel: os detalhes são reais, nada é ampliado. {2}
Pour une image d’un seul tenant, et un rendu plus rapide, lance le jeu à cette taille depuis le lanceur Tequila.|For a single-piece picture and a faster render, start the game at this size from the Tequila launcher.|Para una imagen de una sola pieza y un renderizado más rápido, inicia el juego a este tamaño desde el lanzador de Tequila.|Für ein Bild aus einem Guss und schnelleres Rendern starte das Spiel im Tequila-Launcher in dieser Größe.|Per un’immagine in un solo pezzo e un rendering più rapido, avvia il gioco a questa dimensione dal launcher di Tequila.|Para uma imagem inteira e uma renderização mais rápida, inicie o jogo nesse tamanho pelo launcher do Tequila.
réduite depuis {0}|scaled down from {0}|reducida desde {0}|verkleinert von {0}|ridotta da {0}|reduzida de {0}
un pixel du jeu pour un pixel de la vidéo|one game pixel per video pixel|un píxel del juego por píxel del vídeo|ein Spielpixel pro Videopixel|un pixel del gioco per ogni pixel del video|um pixel do jogo para cada pixel do vídeo
Images|Frames|Imágenes|Bilder|Fotogrammi|Quadros
Poids|File size|Tamaño|Dateigröße|Peso|Tamanho
environ {0}|about {0}|unos {0}|etwa {0}|circa {0}|cerca de {0}
Temps de rendu|Render time|Tiempo de renderizado|Renderzeit|Tempo di rendering|Tempo de renderização
Rendu bien plus long.|Much longer render.|Renderizado mucho más largo.|Deutlich längeres Rendern.|Rendering molto più lungo.|Renderização bem mais longa.
Environ {0} pour ce film, contre {1} en Haute.|About {0} for this film, versus {1} on High.|Unos {0} para esta película, frente a {1} en Alta.|Etwa {0} für diesen Film, gegenüber {1} bei Hoch.|Circa {0} per questo film, contro {1} in Alta.|Cerca de {0} para este filme, contra {1} em Alta.
Rendu bien plus long. Environ {0} pour ce film, contre {1} en Haute.|Much longer render. About {0} for this film, versus {1} on High.|Renderizado mucho más largo. Unos {0} para esta película, frente a {1} en Alta.|Deutlich längeres Rendern. Etwa {0} für diesen Film, gegenüber {1} bei Hoch.|Rendering molto più lungo. Circa {0} per questo film, contro {1} in Alta.|Renderização bem mais longa. Cerca de {0} para este filme, contra {1} em Alta.
Il n’y a pas assez de place : {0} libres sur le disque.|Not enough space: {0} free on the disk.|No hay suficiente espacio: {0} libres en el disco.|Nicht genug Platz: {0} frei auf dem Laufwerk.|Non c’è abbastanza spazio: {0} liberi sul disco.|Não há espaço suficiente: {0} livres no disco.
« {0} » existe déjà : celle-ci s’appellera « {1} ».|“{0}” already exists: this one will be called “{1}”.|«{0}» ya existe: este se llamará «{1}».|„{0}“ gibt es schon: Dieses heißt dann „{1}“.|«{0}» esiste già: questo si chiamerà «{1}».|“{0}” já existe: este se chamará “{1}”.
ViceCut n’a pas pu couper le DLSS dans cette version de Tequila : mets-le sur « Native » dans le menu F10 pour l’image la plus fine.|ViceCut couldn’t turn off DLSS in this version of Tequila: set it to “Native” in the F10 menu for the finest picture.|ViceCut no ha podido desactivar el DLSS en esta versión de Tequila: ponlo en «Native» en el menú F10 para la imagen más nítida.|ViceCut konnte DLSS in dieser Tequila-Version nicht ausschalten: Stelle es im F10-Menü auf „Native“ für das feinste Bild.|ViceCut non è riuscito a disattivare il DLSS in questa versione di Tequila: mettilo su «Native» nel menu F10 per l’immagine più fine.|O ViceCut não conseguiu desativar o DLSS nesta versão do Tequila: coloque em “Native” no menu F10 para a imagem mais nítida.
Le compteur d’images de Tequila est affiché, et ViceCut ne peut pas l’éteindre : cache-le avant le rendu, sinon il sera dans la vidéo.|Tequila’s frame counter is showing and ViceCut can’t turn it off: hide it before rendering, or it will be in the video.|El contador de imágenes de Tequila está visible y ViceCut no puede apagarlo: ocúltalo antes de renderizar o saldrá en el vídeo.|Der Bildzähler von Tequila ist eingeblendet und ViceCut kann ihn nicht ausschalten: Blende ihn vor dem Rendern aus, sonst ist er im Video.|Il contatore di fotogrammi di Tequila è visibile e ViceCut non può spegnerlo: nascondilo prima del rendering, altrimenti sarà nel video.|O contador de quadros do Tequila está visível e o ViceCut não consegue desligá-lo: esconda-o antes de renderizar, senão ele vai aparecer no vídeo.
Le compteur d’images de Tequila est resté affiché : il se voit sans doute dans la vidéo.|Tequila’s frame counter stayed on: it is probably visible in the video.|El contador de imágenes de Tequila siguió visible: probablemente se ve en el vídeo.|Der Bildzähler von Tequila blieb eingeblendet: Er ist im Video wahrscheinlich zu sehen.|Il contatore di fotogrammi di Tequila è rimasto visibile: probabilmente si vede nel video.|O contador de quadros do Tequila continuou visível: provavelmente aparece no vídeo.
ViceCut ne suit pas chaque image du jeu : la vidéo se fera en mode de secours. Cheveux, vêtements et fumée seront peut-être un peu moins précis. La raison est dans journal.txt, dans le dossier de ViceCut.|ViceCut can’t follow every frame of the game: the video will be made in fallback mode. Hair, clothes and smoke may be slightly less accurate. The reason is in journal.txt, in the ViceCut folder.|ViceCut no puede seguir cada imagen del juego: el vídeo se hará en modo de reserva. El pelo, la ropa y el humo quizá sean algo menos precisos. El motivo está en journal.txt, en la carpeta de ViceCut.|ViceCut kann nicht jedem Bild des Spiels folgen: Das Video entsteht im Ersatzmodus. Haare, Kleidung und Rauch sind vielleicht etwas ungenauer. Der Grund steht in journal.txt im Ordner von ViceCut.|ViceCut non riesce a seguire ogni immagine del gioco: il video si farà in modalità di riserva. Capelli, vestiti e fumo potrebbero essere un po’ meno precisi. Il motivo è in journal.txt, nella cartella di ViceCut.|O ViceCut não consegue acompanhar cada imagem do jogo: o vídeo será feito em modo de reserva. Cabelos, roupas e fumaça podem ficar um pouco menos precisos. O motivo está em journal.txt, na pasta do ViceCut.
ViceCut ne peut pas allumer le DLSS 5 dans cette version de Tequila : la vidéo se fera sans.|ViceCut can’t turn on DLSS 5 in this version of Tequila: the video will be made without it.|ViceCut no puede activar el DLSS 5 en esta versión de Tequila: el vídeo se hará sin él.|ViceCut kann DLSS 5 in dieser Tequila-Version nicht einschalten: Das Video entsteht ohne.|ViceCut non può attivare il DLSS 5 in questa versione di Tequila: il video si farà senza.|O ViceCut não consegue ativar o DLSS 5 nesta versão do Tequila: o vídeo será feito sem ele.
{0}, #1 images par seconde|{0}, #1 frames per second|{0}, #1 imágenes por segundo|{0}, #1 Bilder pro Sekunde|{0}, #1 fotogrammi al secondo|{0}, #1 quadros por segundo
Avancement|Progress|Progreso|Fortschritt|Avanzamento|Progresso
Depuis le début|Since the start|Desde el inicio|Seit Beginn|Dall’inizio|Desde o início
Le jeu calcule chaque image sans se presser : ce que tu vois est la vidéo, au ralenti et sans le son. Laisse le jeu affiché jusqu’au bout.|The game computes each frame without rushing: what you see is the video, in slow motion and without sound. Keep the game on screen until the end.|El juego calcula cada imagen sin prisa: lo que ves es el vídeo, a cámara lenta y sin sonido. Deja el juego en pantalla hasta el final.|Das Spiel berechnet jedes Bild in Ruhe: Was du siehst, ist das Video, in Zeitlupe und ohne Ton. Lass das Spiel bis zum Ende sichtbar.|Il gioco calcola ogni immagine senza fretta: quello che vedi è il video, al rallentatore e senza audio. Lascia il gioco sullo schermo fino alla fine.|O jogo calcula cada quadro sem pressa: o que você vê é o vídeo, em câmera lenta e sem som. Deixe o jogo na tela até o fim.
Arrêter maintenant ? Ce qui est déjà rendu sera perdu.|Stop now? What has been rendered so far will be lost.|¿Parar ahora? Lo que ya se ha renderizado se perderá.|Jetzt stoppen? Das bisher Gerenderte geht verloren.|Fermare adesso? Ciò che è già renderizzato andrà perso.|Parar agora? O que já foi renderizado será perdido.
Continuer|Continue|Continuar|Weiter|Continua|Continuar
Arrêter|Stop|Parar|Stoppen|Ferma|Parar
Annuler le rendu|Cancel the render|Cancelar el renderizado|Rendern abbrechen|Annulla il rendering|Cancelar a renderização
La vidéo est prête|The video is ready|El vídeo está listo|Das Video ist fertig|Il video è pronto|O vídeo está pronto
{0}, #1 par seconde|{0}, #1 per second|{0}, #1 por segundo|{0}, #1 pro Sekunde|{0}, #1 al secondo|{0}, #1 por segundo
Rendue en|Rendered in|Renderizado en|Gerendert in|Renderizzato in|Renderizado em
Ouvrir le dossier|Open the folder|Abrir la carpeta|Ordner öffnen|Apri la cartella|Abrir a pasta
Autre rendu|Another render|Otro renderizado|Weiteres Rendering|Altro rendering|Outra renderização
Le rendu s’est arrêté|The render stopped|El renderizado se ha detenido|Das Rendern wurde gestoppt|Il rendering si è fermato|A renderização parou
Aucun fichier incomplet n’est resté dans ton dossier.|No incomplete file was left in your folder.|No ha quedado ningún archivo incompleto en tu carpeta.|In deinem Ordner ist keine unvollständige Datei geblieben.|Nessun file incompleto è rimasto nella tua cartella.|Nenhum arquivo incompleto ficou na sua pasta.
Revenir aux réglages|Back to the settings|Volver a los ajustes|Zurück zu den Einstellungen|Torna alle impostazioni|Voltar às configurações
Presque fini|Almost done|Casi listo|Fast fertig|Quasi finito|Quase pronto
Mise en route|Starting up|Arrancando|Startet|Avvio|Iniciando
Encore {0}|{0} left|Quedan {0}|Noch {0}|Ancora {0}|Faltam {0}
{0}, le jeu charge la scène|{0}, the game is loading the scene|{0}, el juego carga la escena|{0}, das Spiel lädt die Szene|{0}, il gioco carica la scena|{0}, o jogo está carregando a cena
le jeu charge la scène|the game is loading the scene|el juego carga la escena|das Spiel lädt die Szene|il gioco carica la scena|o jogo está carregando a cena
Le son rejoint l’image|Adding the sound to the picture|El sonido se une a la imagen|Ton und Bild werden verbunden|L’audio si unisce all’immagine|O som se junta à imagem
Clip {0} sur {1} : {2}|Clip {0} of {1}: {2}|Clip {0} de {1}: {2}|Clip {0} von {1}: {2}|Clip {0} di {1}: {2}|Clipe {0} de {1}: {2}
#0 sur #1|#0 of #1|#0 de #1|#0 von #1|#0 di #1|#0 de #1
#0 images par seconde|#0 frames per second|#0 imágenes por segundo|#0 Bilder pro Sekunde|#0 fotogrammi al secondo|#0 quadros por segundo
Calcule l’image à la tête de lecture comme dans la vidéo|Computes the frame at the playhead as in the video|Calcula la imagen del cabezal como en el vídeo|Berechnet das Bild am Abspielkopf wie im Video|Calcola l’immagine alla testina come nel video|Calcula o quadro no cursor como no vídeo
Aperçu|Preview|Vista previa|Vorschau|Anteprima|Prévia
Ce qui est rendu|What gets rendered|Lo que se renderiza|Was gerendert wird|Cosa viene renderizzato|O que é renderizado
Début du passage|Start of the section|Inicio del tramo|Anfang des Abschnitts|Inizio del passaggio|Início do trecho
Fin du passage|End of the section|Fin del tramo|Ende des Abschnitts|Fine del passaggio|Fim do trecho
Tout le film|Whole film|Toda la película|Ganzer Film|Tutto il film|Filme inteiro
Un passage|A section|Un tramo|Ein Abschnitt|Un passaggio|Um trecho
Passage de {0} : tire ses bords pour l’ajuster|{0} section: drag its edges to adjust it|Tramo de {0}: arrastra sus bordes para ajustarlo|Abschnitt von {0}: Ziehe an den Rändern, um ihn anzupassen|Passaggio di {0}: trascina i bordi per regolarlo|Trecho de {0}: arraste as bordas para ajustar
Film de {0}|{0} film|Película de {0}|Film von {0}|Film di {0}|Filme de {0}
le jeu ne répond pas|the game is not responding|el juego no responde|das Spiel antwortet nicht|il gioco non risponde|o jogo não responde
Le fichier de « {0} » n’existe plus : retire cette musique du film ou importe-la de nouveau.|The file for “{0}” no longer exists: remove this music from the film or import it again.|El archivo de «{0}» ya no existe: quita esta música de la película o impórtala de nuevo.|Die Datei von „{0}“ gibt es nicht mehr: Entferne diese Musik aus dem Film oder importiere sie neu.|Il file di «{0}» non esiste più: rimuovi questa musica dal film o importala di nuovo.|O arquivo de “{0}” não existe mais: remova esta música do filme ou importe-a de novo.
préparation|getting ready|preparación|Vorbereitung|preparazione|preparação
L’image de la vidéo à cet instant|The video frame at this moment|La imagen del vídeo en este instante|Das Videobild in diesem Moment|L’immagine del video in questo istante|O quadro do vídeo neste instante
Clique pour la voir à sa vraie taille|Click to see it at full size|Haz clic para verla a tamaño real|Klicke, um es in Originalgröße zu sehen|Clicca per vederla a grandezza reale|Clique para ver em tamanho real
Aperçu de la vidéo, {0}|Video preview, {0}|Vista previa del vídeo, {0}|Videovorschau, {0}|Anteprima del video, {0}|Prévia do vídeo, {0}
Pas d’aperçu : {0}|No preview: {0}|Sin vista previa: {0}|Keine Vorschau: {0}|Nessuna anteprima: {0}|Sem prévia: {0}
Calcul de l’aperçu|Computing the preview|Calculando la vista previa|Vorschau wird berechnet|Calcolo dell’anteprima|Calculando a prévia
Clique pour la revoir en entier|Click to see all of it again|Haz clic para volver a verla entera|Klicke, um es wieder ganz zu sehen|Clicca per rivederla intera|Clique para vê-la inteira de novo
mise en place de la scène|setting up the scene|preparando la escena|Szene wird aufgebaut|preparazione della scena|montando a cena
mise en place de la scène{0}|setting up the scene{0}|preparando la escena{0}|Szene wird aufgebaut{0}|preparazione della scena{0}|montando a cena{0}
un clip du film n’a pas pu s’ouvrir|a clip in the film couldn’t be opened|no se ha podido abrir un clip de la película|ein Clip im Film ließ sich nicht öffnen|una clip del film non si è aperta|um clipe do filme não pôde ser aberto
un clip du film met trop longtemps à s’ouvrir|a clip in the film takes too long to open|un clip de la película tarda demasiado en abrirse|ein Clip im Film braucht zu lange zum Öffnen|una clip del film impiega troppo tempo ad aprirsi|um clipe do filme demora demais para abrir
Rendu annulé.|Render cancelled.|Renderizado cancelado.|Rendern abgebrochen.|Rendering annullato.|Renderização cancelada.
images|frames|imágenes|Bilder|fotogrammi|quadros
Phares éteints|Headlights off|Faros apagados|Scheinwerfer aus|Fari spenti|Faróis apagados
Phares allumés|Headlights on|Faros encendidos|Scheinwerfer an|Fari accesi|Faróis acesos
Pleins phares|High beams|Luces largas|Fernlicht|Abbaglianti|Farol alto
Néons éteints|Neons off|Neones apagados|Neons aus|Neon spenti|Neons apagados
Néons allumés|Neons on|Neones encendidos|Neons an|Neon accesi|Neons acesos
Gyrophares éteints|Beacons off|Sirenas apagadas|Blaulicht aus|Lampeggianti spenti|Giroflex apagado
Gyrophares allumés|Beacons on|Sirenas encendidas|Blaulicht an|Lampeggianti accesi|Giroflex aceso
Dégâts|Damage|Daños|Schäden|Danni|Danos
Garder neuve|Keep pristine|Mantener como nuevo|Wie neu halten|Tieni come nuova|Manter como novo
Ce véhicule reste sans bosse, sans rayure et sans pièce arrachée du début à la fin du clip, même s’il s’abîme dans l’enregistrement. Vaut aussi pour la vidéo exportée.|This vehicle stays free of dents, scratches and torn-off parts from start to finish of the clip, even if it gets damaged in the recording. Also applies to the exported video.|Este vehículo queda sin abolladuras, arañazos ni piezas arrancadas durante todo el clip, aunque se dañe en la grabación. También vale para el vídeo exportado.|Dieses Fahrzeug bleibt im ganzen Clip ohne Beulen, Kratzer und abgerissene Teile, auch wenn es in der Aufnahme beschädigt wird. Gilt auch für das exportierte Video.|Questo veicolo resta senza ammaccature, graffi o pezzi staccati dall’inizio alla fine della clip, anche se si rovina nella registrazione. Vale anche per il video esportato.|Este veículo fica sem amassados, arranhões ou peças arrancadas do início ao fim do clipe, mesmo que se danifique na gravação. Vale também para o vídeo exportado.
Cet instant du clip n’est pas dans le film.|This moment of the clip is not in the film.|Este instante del clip no está en la película.|Dieser Moment des Clips ist nicht im Film.|Questo istante della clip non è nel film.|Este instante do clipe não está no filme.
Phares, néons et gyrophares|Headlights, neons and beacons|Faros, neones y sirenas|Scheinwerfer, Neons und Blaulicht|Fari, neon e lampeggianti|Faróis, neons e giroflex
Phares|Headlights|Faros|Scheinwerfer|Fari|Faróis
Éteints|Off|Apagados|Aus|Spenti|Apagados
Allumés|On|Encendidos|An|Accesi|Acesos
Pleins|High|Largas|Fernlicht|Abbaglianti|Alto
Néons|Neons|Neones|Neons|Neon|Neons
Gyrophares|Beacons|Sirenas|Blaulicht|Lampeggianti|Giroflex
Pour|For|Para|Für|Per|Para
Ce clip|This clip|Este clip|Dieser Clip|Questa clip|Este clipe
ce clip|this clip|este clip|dieser Clip|questa clip|este clipe
Dès ici|From here|Desde aquí|Ab hier|Da qui|Daqui
Tous|All|Todos|Alle|Tutti|Todos
« Ce clip » : seulement le morceau de la table de montage qui est sous la tête de lecture. « Dès ici » : de la tête de lecture jusqu’à la fin de ce morceau. « Tous » : tous les morceaux tirés du même enregistrement.|“This clip”: only the timeline piece under the playhead. “From here”: from the playhead to the end of that piece. “All”: every piece taken from the same recording.|«Este clip»: solo el fragmento de la línea de tiempo bajo el cabezal. «Desde aquí»: del cabezal al final de ese fragmento. «Todos»: todos los fragmentos de la misma grabación.|„Dieser Clip“: nur der Abschnitt unter dem Abspielkopf. „Ab hier“: vom Abspielkopf bis zum Ende dieses Abschnitts. „Alle“: alle Abschnitte aus derselben Aufnahme.|«Questa clip»: solo il pezzo della timeline sotto la testina. «Da qui»: dalla testina alla fine di quel pezzo. «Tutti»: tutti i pezzi della stessa registrazione.|“Este clipe”: só o trecho da linha do tempo sob o cursor. “Daqui”: do cursor até o fim desse trecho. “Todos”: todos os trechos da mesma gravação.
Enlever ce réglage|Remove this setting|Quitar este ajuste|Diese Einstellung entfernen|Rimuovi questa impostazione|Remover este ajuste
dès {0}|from {0}|desde {0}|ab {0}|da {0}|desde {0}
tous, dès {0}|all, from {0}|todos, desde {0}|alle, ab {0}|tutti, da {0}|todos, desde {0}
Sans réglage, ce sont les feux de l’enregistrement. Les néons et les gyrophares ne changent rien sur un véhicule qui n’en a pas.|With no setting, the recording’s lights are used. Neons and beacons change nothing on a vehicle that has none.|Sin ajuste, se usan las luces de la grabación. Los neones y las sirenas no cambian nada en un vehículo que no los tiene.|Ohne Einstellung gelten die Lichter der Aufnahme. Neons und Blaulicht ändern nichts an Fahrzeugen, die keine haben.|Senza impostazione valgono le luci della registrazione. Neon e lampeggianti non cambiano nulla su un veicolo che non li ha.|Sem ajuste, valem as luzes da gravação. Neons e giroflex não mudam nada em um veículo que não os tem.
Mo|MB|MB|MB|MB|MB
Go|GB|GB|GB|GB|GB
Kit carrosserie|Body kit|Kit de carrocería|Bodykit|Kit carrozzeria|Kit de carroceria
Pare-chocs avant|Front bumper|Parachoques delantero|Stoßstange vorn|Paraurti anteriore|Para-choque dianteiro
Ailettes avant|Front canards|Aletas delanteras|Canards vorn|Alette anteriori|Aletas dianteiras
Lame avant|Front splitter|Splitter delantero|Frontsplitter|Splitter anteriore|Splitter dianteiro
Pare-chocs arrière|Rear bumper|Parachoques trasero|Stoßstange hinten|Paraurti posteriore|Para-choque traseiro
Diffuseur|Diffuser|Difusor|Diffusor|Diffusore|Difusor
Lames de bas de caisse|Side skirt splitters|Splitters laterales|Seitensplitter|Lame minigonne|Lâminas da saia lateral
Bas de caisse|Side skirts|Faldones laterales|Seitenschweller|Minigonne|Saias laterais
Pare-buffle|Bull bar|Defensa|Frontbügel|Bull bar|Quebra-mato
Aile gauche|Left fender|Aleta izquierda|Linker Kotflügel|Parafango sinistro|Para-lama esquerdo
Aile droite|Right fender|Aleta derecha|Rechter Kotflügel|Parafango destro|Para-lama direito
Portières avant|Front doors|Puertas delanteras|Türen vorn|Portiere anteriori|Portas dianteiras
Portières arrière|Rear doors|Puertas traseras|Türen hinten|Portiere posteriori|Portas traseiras
Portières|Doors|Puertas|Türen|Portiere|Portas
Capot|Bonnet|Capó|Motorhaube|Cofano|Capô
Calandre|Grille|Parrilla|Kühlergrill|Calandra|Grade
Rétroviseurs|Mirrors|Retrovisores|Spiegel|Specchietti|Retrovisores
Coffre|Boot|Maletero|Kofferraum|Bagagliaio|Porta-malas
Aileron|Spoiler|Alerón|Heckflügel|Alettone|Aerofólio
Petit aileron|Lip spoiler|Alerón pequeño|Kleiner Spoiler|Spoiler piccolo|Spoiler pequeno
Toit|Roof|Techo|Dach|Tetto|Teto
Prises d’air du toit|Roof scoops|Tomas de aire del techo|Dachlufteinlässe|Prese d’aria sul tetto|Entradas de ar do teto
Sur le toit|On the roof|Sobre el techo|Auf dem Dach|Sul tetto|Sobre o teto
Bavettes avant|Front mudflaps|Faldillas delanteras|Schmutzfänger vorn|Paraspruzzi anteriori|Para-barros dianteiros
Bavettes arrière|Rear mudflaps|Faldillas traseras|Schmutzfänger hinten|Paraspruzzi posteriori|Para-barros traseiros
Schnorkel|Snorkel|Snorkel|Schnorchel|Snorkel|Snorkel
Coffre à outils gauche|Left toolbox|Caja de herramientas izquierda|Werkzeugkiste links|Cassetta attrezzi sinistra|Caixa de ferramentas esquerda
Coffre à outils droit|Right toolbox|Caja de herramientas derecha|Werkzeugkiste rechts|Cassetta attrezzi destra|Caixa de ferramentas direita
Chargement|Cargo|Carga|Ladung|Carico|Carga
Châssis|Chassis|Chasis|Fahrgestell|Telaio|Chassi
Aérodynamique|Aero|Aerodinámica|Aerodynamik|Aerodinamica|Aerodinâmica
Sangle de remorquage|Tow strap|Correa de remolque|Abschleppschlaufe|Cinghia di traino|Cinta de reboque
Attaches de capot|Bonnet pins|Cierres de capó|Haubenhalter|Ganci del cofano|Travas do capô
Pièces à retirer|Removable parts|Piezas a quitar|Teile entfernen|Pezzi da togliere|Peças a remover
Pare-brise|Windscreen|Parabrisas|Windschutzscheibe|Parabrezza|Para-brisa
Guidon|Handlebars|Manillar|Lenker|Manubrio|Guidão
Fourche|Forks|Horquilla|Gabel|Forcella|Garfo
Garde-boue avant|Front mudguard|Guardabarros delantero|Schutzblech vorn|Parafango anteriore|Para-lama dianteiro
Garde-boue arrière|Rear mudguard|Guardabarros trasero|Schutzblech hinten|Parafango posteriore|Para-lama traseiro
Dossier passager|Sissy bar|Respaldo del pasajero|Sissybar|Schienale passeggero|Encosto do passageiro
Carénage avant|Front fairing|Carenado delantero|Verkleidung vorn|Carena anteriore|Carenagem dianteira
Carénage arrière|Rear fairing|Carenado trasero|Verkleidung hinten|Carena posteriore|Carenagem traseira
Équipement arrière|Rear equipment|Equipamiento trasero|Heckausstattung|Equipaggiamento posteriore|Equipamento traseiro
Réservoir|Fuel tank|Depósito|Tank|Serbatoio|Tanque
Couronne|Sprocket|Corona|Kettenrad|Corona|Coroa
Peinture|Paint|Pintura|Lackierung|Vernice|Pintura
Couleur principale|Primary colour|Color principal|Hauptfarbe|Colore principale|Cor principal
Finition principale|Primary finish|Acabado principal|Hauptlack|Finitura principale|Acabamento principal
Reflets principaux|Primary pearlescent|Reflejos principales|Hauptperlglanz|Riflessi principali|Perolado principal
Couleur secondaire|Secondary colour|Color secundario|Zweitfarbe|Colore secondario|Cor secundária
Finition secondaire|Secondary finish|Acabado secundario|Zweitlack|Finitura secondaria|Acabamento secundário
Reflets secondaires|Secondary pearlescent|Reflejos secundarios|Zweitperlglanz|Riflessi secondari|Perolado secundário
Troisième couleur|Third colour|Tercer color|Dritte Farbe|Terzo colore|Terceira cor
Troisième finition|Third finish|Tercer acabado|Dritter Lack|Terza finitura|Terceiro acabamento
Troisièmes reflets|Third pearlescent|Terceros reflejos|Dritter Perlglanz|Terzi riflessi|Terceiro perolado
Quatrième couleur|Fourth colour|Cuarto color|Vierte Farbe|Quarto colore|Quarta cor
Quatrième finition|Fourth finish|Cuarto acabado|Vierter Lack|Quarta finitura|Quarto acabamento
Quatrièmes reflets|Fourth pearlescent|Cuartos reflejos|Vierter Perlglanz|Quarti riflessi|Quarto perolado
Cinquième couleur|Fifth colour|Quinto color|Fünfte Farbe|Quinto colore|Quinta cor
Cinquième finition|Fifth finish|Quinto acabado|Fünfter Lack|Quinta finitura|Quinto acabamento
Covering|Wrap|Vinilado|Folierung|Wrapping|Envelopamento
Couleur du covering|Wrap colour|Color del vinilado|Folienfarbe|Colore del wrapping|Cor do envelopamento
Deuxième couleur du covering|Second wrap colour|Segundo color del vinilado|Zweite Folienfarbe|Secondo colore del wrapping|Segunda cor do envelopamento
Troisième couleur du covering|Third wrap colour|Tercer color del vinilado|Dritte Folienfarbe|Terzo colore del wrapping|Terceira cor do envelopamento
Ailes arrière|Rear fenders|Aletas traseras|Kotflügel hinten|Parafanghi posteriori|Para-lamas traseiros
Ailes avant|Front fenders|Aletas delanteras|Kotflügel vorn|Parafanghi anteriori|Para-lamas dianteiros
Poignées de porte|Door handles|Tiradores|Türgriffe|Maniglie|Maçanetas
Échappement|Exhaust|Escape|Auspuff|Scarico|Escapamento
Sigles|Badges|Emblemas|Embleme|Stemmi|Emblemas
Livrées et autocollants|Liveries and stickers|Libreas y pegatinas|Lackdesigns und Aufkleber|Livree e adesivi|Pinturas e adesivos
Livrée|Livery|Librea|Lackdesign|Livrea|Pintura temática
Deuxième livrée|Second livery|Segunda librea|Zweites Lackdesign|Seconda livrea|Segunda pintura temática
Livrée du toit|Roof livery|Librea del techo|Dachdesign|Livrea del tetto|Pintura do teto
Livrée du pare-chocs avant|Front bumper livery|Librea del parachoques delantero|Design Stoßstange vorn|Livrea paraurti anteriore|Pintura do para-choque dianteiro
Livrée du pare-chocs arrière|Rear bumper livery|Librea del parachoques trasero|Design Stoßstange hinten|Livrea paraurti posteriore|Pintura do para-choque traseiro
Autocollants|Stickers|Pegatinas|Aufkleber|Adesivi|Adesivos
Autocollant de marque|Brand sticker|Pegatina de marca|Markenaufkleber|Adesivo della marca|Adesivo da marca
Marquage des pneus|Tyre lettering|Rotulado de neumáticos|Reifenbeschriftung|Scritte pneumatici|Letras dos pneus
Marquage des étriers|Caliper lettering|Rotulado de pinzas|Bremssattelbeschriftung|Scritte pinze|Letras das pinças
Marquage des jantes|Rim lettering|Rotulado de llantas|Felgenbeschriftung|Scritte cerchi|Letras das rodas
Ruban sur les phares|Headlight tape|Cinta en los faros|Scheinwerfer-Tape|Nastro sui fari|Fita nos faróis
Autocollant de lunette|Rear window sticker|Pegatina de luneta|Heckscheibenaufkleber|Adesivo lunotto|Adesivo do vidro traseiro
Dessin de lunette|Rear window design|Dibujo de luneta|Heckscheibendesign|Disegno lunotto|Desenho do vidro traseiro
Bandeau de pare-brise|Windscreen banner|Banda de parabrisas|Blendstreifen|Fascia parabrezza|Faixa do para-brisa
Autocollant de pare-chocs arrière|Rear bumper sticker|Pegatina del parachoques trasero|Aufkleber Stoßstange hinten|Adesivo paraurti posteriore|Adesivo do para-choque traseiro
Autocollant de vitre arrière|Rear side window sticker|Pegatina de ventanilla trasera|Aufkleber hintere Scheibe|Adesivo finestrino posteriore|Adesivo da janela traseira
Jantes et pneus|Rims and tyres|Llantas y neumáticos|Felgen und Reifen|Cerchi e pneumatici|Rodas e pneus
Jantes|Rims|Llantas|Felgen|Cerchi|Rodas
Jantes avant|Front rims|Llantas delanteras|Felgen vorn|Cerchi anteriori|Rodas dianteiras
Jantes arrière|Rear rims|Llantas traseras|Felgen hinten|Cerchi posteriori|Rodas traseiras
Taille des jantes|Rim size|Tamaño de llantas|Felgengröße|Misura cerchi|Tamanho das rodas
Taille à l’avant|Front size|Tamaño delante|Größe vorn|Misura anteriore|Tamanho na frente
Taille à l’arrière|Rear size|Tamaño detrás|Größe hinten|Misura posteriore|Tamanho atrás
Largeur|Width|Anchura|Breite|Larghezza|Largura
Largeur à l’avant|Front width|Anchura delante|Breite vorn|Larghezza anteriore|Largura na frente
Largeur à l’arrière|Rear width|Anchura detrás|Breite hinten|Larghezza posteriore|Largura atrás
Déport|Offset|Offset|Einpresstiefe|Offset|Offset
Carrossage|Camber|Caída|Sturz|Campanatura|Cambagem
Carrossage avant|Front camber|Caída delantera|Sturz vorn|Campanatura anteriore|Cambagem dianteira
Carrossage arrière|Rear camber|Caída trasera|Sturz hinten|Campanatura posteriore|Cambagem traseira
Pneus|Tyres|Neumáticos|Reifen|Pneumatici|Pneus
Pneus arrière|Rear tyres|Neumáticos traseros|Reifen hinten|Pneumatici posteriori|Pneus traseiros
Gomme|Compound|Compuesto|Gummimischung|Mescola|Composto
Sculptures|Tread|Dibujo|Profil|Battistrada|Banda de rodagem
Sculptures arrière|Rear tread|Dibujo trasero|Profil hinten|Battistrada posteriore|Banda de rodagem traseira
Flancs|Sidewalls|Flancos|Flanken|Fianchi|Laterais do pneu
Flancs arrière|Rear sidewalls|Flancos traseros|Flanken hinten|Fianchi posteriori|Laterais dos pneus traseiros
Pneus renforcés|Bulletproof tyres|Neumáticos reforzados|Verstärkte Reifen|Pneumatici rinforzati|Pneus reforçados
Freins|Brakes|Frenos|Bremsen|Freni|Freios
Étriers|Calipers|Pinzas|Bremssättel|Pinze|Pinças
Étriers avant|Front calipers|Pinzas delanteras|Bremssättel vorn|Pinze anteriori|Pinças dianteiras
Étriers arrière|Rear calipers|Pinzas traseras|Bremssättel hinten|Pinze posteriori|Pinças traseiras
Couleur des jantes|Rim colour|Color de llantas|Felgenfarbe|Colore cerchi|Cor das rodas
Finition des jantes|Rim finish|Acabado de llantas|Felgenlack|Finitura cerchi|Acabamento das rodas
Finition du rebord|Lip finish|Acabado del borde|Felgenhornlack|Finitura del bordo|Acabamento da borda
Finition des branches|Spoke finish|Acabado de los radios|Speichenlack|Finitura delle razze|Acabamento dos raios
Éclairage|Lighting|Iluminación|Beleuchtung|Illuminazione|Iluminação
Teinte des phares|Headlight tint|Tinte de faros|Scheinwerfertönung|Tinta dei fari|Película dos faróis
Teinte des feux arrière|Tail light tint|Tinte de luces traseras|Rücklichttönung|Tinta dei fanali|Película das lanternas
Feux du toit|Roof lights|Luces del techo|Dachlichter|Luci sul tetto|Luzes do teto
Néons du modèle|Model’s own neons|Neones del modelo|Neons des Modells|Neon del modello|Neons do modelo
Lumières des jantes|Rim lights|Luces de llantas|Felgenlichter|Luci dei cerchi|Luzes das rodas
Gyrophares intérieurs|Interior beacons|Sirenas interiores|Blaulicht innen|Lampeggianti interni|Giroflex interno
Teinte des feux de recul|Reverse light tint|Tinte de luces de marcha atrás|Rückfahrlichttönung|Tinta luci retromarcia|Película da luz de ré
Vitres|Windows|Ventanillas|Scheiben|Vetri|Vidros
Vitres avant|Front windows|Ventanillas delanteras|Scheiben vorn|Vetri anteriori|Vidros dianteiros
Vitres arrière|Rear windows|Ventanillas traseras|Scheiben hinten|Vetri posteriori|Vidros traseiros
Toutes les vitres|All windows|Todas las ventanillas|Alle Scheiben|Tutti i vetri|Todos os vidros
Forme des vitres|Window shape|Forma de las ventanillas|Scheibenform|Forma dei vetri|Formato dos vidros
Moteur et châssis|Engine and chassis|Motor y chasis|Motor und Fahrwerk|Motore e telaio|Motor e chassi
Moteur|Engine|Motor|Motor|Motore|Motor
Son du moteur|Engine sound|Sonido del motor|Motorsound|Suono del motore|Som do motor
Son de remplacement|Replacement sound|Sonido alternativo|Ersatzsound|Suono sostitutivo|Som substituto
Turbo|Turbo|Turbo|Turbo|Turbo|Turbo
Suspension|Suspension|Suspensión|Fahrwerk|Sospensioni|Suspensão
Suspension avant|Front suspension|Suspensión delantera|Fahrwerk vorn|Sospensione anteriore|Suspensão dianteira
Suspension arrière|Rear suspension|Suspensión trasera|Fahrwerk hinten|Sospensione posteriore|Suspensão traseira
Hauteur de caisse|Ride height|Altura de la carrocería|Fahrzeughöhe|Altezza da terra|Altura da carroceria
Hauteur de l’arrière|Rear height|Altura trasera|Höhe hinten|Altezza posteriore|Altura traseira
Blindage|Armour|Blindaje|Panzerung|Blindatura|Blindagem
Habitacle|Interior|Habitáculo|Innenraum|Abitacolo|Interior
Intérieur|Interior|Interior|Innenraum|Interni|Interior
Sièges|Seats|Asientos|Sitze|Sedili|Bancos
Siège conducteur|Driver’s seat|Asiento del conductor|Fahrersitz|Sedile conducente|Banco do motorista
Siège passager|Passenger seat|Asiento del pasajero|Beifahrersitz|Sedile passeggero|Banco do passageiro
Volant|Steering wheel|Volante|Lenkrad|Volante|Volante
Arceau|Roll cage|Barra antivuelco|Überrollkäfig|Roll-bar|Gaiola
Arceau de sécurité|Roll cage|Jaula antivuelco|Überrollkäfig|Roll-bar|Gaiola de proteção
Intérieur du coffre|Boot interior|Interior del maletero|Kofferrauminnenraum|Interno bagagliaio|Interior do porta-malas
Haut-parleurs|Speakers|Altavoces|Lautsprecher|Altoparlanti|Alto-falantes
Couleur des sièges|Seat colour|Color de asientos|Sitzfarbe|Colore sedili|Cor dos bancos
Couleur du volant|Steering wheel colour|Color del volante|Lenkradfarbe|Colore volante|Cor do volante
Plaque|Plate|Matrícula|Kennzeichen|Targa|Placa
Plaques|Plates|Matrículas|Kennzeichen|Targhe|Placas
Fond de la plaque|Plate background|Fondo de matrícula|Kennzeichenhintergrund|Sfondo targa|Fundo da placa
Plaque avant|Front plate|Matrícula delantera|Kennzeichen vorn|Targa anteriore|Placa dianteira
État et usure|Condition and wear|Estado y desgaste|Zustand|Stato e usura|Estado e desgaste
Usure|Wear|Desgaste|Verschleiß|Usura|Desgaste
Carrosserie|Bodywork|Carrocería|Karosserie|Carrozzeria|Carroceria
carrosserie complète|full bodywork|carrocería completa|komplette Karosserie|carrozzeria completa|carroceria completa
moteur préparé|tuned engine|motor preparado|getunter Motor|motore elaborato|motor preparado
échappement|exhaust|escape|Auspuff|scarico|escapamento
équipement de toit|roof equipment|equipamiento de techo|Dachausstattung|equipaggiamento sul tetto|equipamento de teto
prises d’air|air scoops|tomas de aire|Lufteinlässe|prese d’aria|entradas de ar
feux de toit|roof lights|luces de techo|Dachlichter|luci sul tetto|luzes de teto
phares teintés|tinted headlights|faros tintados|getönte Scheinwerfer|fari oscurati|faróis escurecidos
feux teintés|tinted lights|luces tintadas|getönte Lichter|fanali oscurati|lanternas escurecidas
Clair brillant|Glossy clear|Claro brillante|Klar glänzend|Chiaro lucido|Claro brilhante
Fumé léger|Light smoke|Ahumado ligero|Leicht getönt|Fumé leggero|Fumê leve
Fumé|Smoked|Ahumado|Getönt|Fumé|Fumê
Fumé foncé|Dark smoke|Ahumado oscuro|Dunkel getönt|Fumé scuro|Fumê escuro
Rouge|Red|Rojo|Rot|Rosso|Vermelho
Ambre|Amber|Ámbar|Bernstein|Ambra|Âmbar
Jaune|Yellow|Amarillo|Gelb|Giallo|Amarelo
Turquoise|Turquoise|Turquesa|Türkis|Turchese|Turquesa
Bleu|Blue|Azul|Blau|Blu|Azul
Violet|Purple|Violeta|Violett|Viola|Roxo
Rose|Pink|Rosa|Rosa|Rosa|Rosa
Transparent|Transparent|Transparente|Transparent|Trasparente|Transparente
Rouge pâle|Pale red|Rojo pálido|Blassrot|Rosso pallido|Vermelho claro
2 temps|2-stroke|2 tiempos|Zweitakter|2 tempi|2 tempos
2 temps (Manchez)|2-stroke (Manchez)|2 tiempos (Manchez)|Zweitakter (Manchez)|2 tempi (Manchez)|2 tempos (Manchez)
2 temps (Cliffhanger)|2-stroke (Cliffhanger)|2 tiempos (Cliffhanger)|Zweitakter (Cliffhanger)|2 tempi (Cliffhanger)|2 tempos (Cliffhanger)
moteur 2 temps|2-stroke engine|motor de 2 tiempos|Zweitaktmotor|motore 2 tempi|motor 2 tempos
Moteur #0|Engine #0|Motor #0|Motor #0|Motore #0|Motor #0
Cyan|Cyan|Cian|Cyan|Ciano|Ciano
Jaune citron|Lemon yellow|Amarillo limón|Zitronengelb|Giallo limone|Amarelo-limão
Orange|Orange|Naranja|Orange|Arancione|Laranja
Grand angle, 54°|Wide angle, 54°|Gran ángulo, 54°|Großer Einschlag, 54°|Grande angolo, 54°|Ângulo grande, 54°
Très grand angle, 75°|Extra wide angle, 75°|Ángulo muy grande, 75°|Sehr großer Einschlag, 75°|Angolo molto grande, 75°|Ângulo muito grande, 75°
Retiré|Removed|Quitado|Entfernt|Tolto|Removido
Retirés|Removed|Quitados|Entfernt|Tolti|Removidos
Retirée|Removed|Quitada|Entfernt|Tolta|Removida
Retirées|Removed|Quitadas|Entfernt|Tolte|Removidas
Sans la gauche|Without the left|Sin la izquierda|Ohne die linke|Senza la sinistra|Sem a esquerda
Sans la droite|Without the right|Sin la derecha|Ohne die rechte|Senza la destra|Sem a direita
Aile avant gauche|Front left fender|Aleta delantera izquierda|Kotflügel vorn links|Parafango anteriore sinistro|Para-lama dianteiro esquerdo
Aile avant droite|Front right fender|Aleta delantera derecha|Kotflügel vorn rechts|Parafango anteriore destro|Para-lama dianteiro direito
Sans le gauche|Without the left|Sin el izquierdo|Ohne den linken|Senza il sinistro|Sem o esquerdo
Sans le droit|Without the right|Sin el derecho|Ohne den rechten|Senza il destro|Sem o direito
Toutes retirées|All removed|Todas quitadas|Alle entfernt|Tutti tolti|Todos removidos
Sans pare-brise|No windscreen|Sin parabrisas|Ohne Windschutzscheibe|Senza parabrezza|Sem para-brisa
Sans lunette|No rear window|Sin luneta|Ohne Heckscheibe|Senza lunotto|Sem vidro traseiro
Sans vitres de côté|No side windows|Sin ventanillas laterales|Ohne Seitenscheiben|Senza vetri laterali|Sem vidros laterais
Banquette|Rear seat|Asiento trasero|Rückbank|Divano posteriore|Banco traseiro
Roues|Wheels|Ruedas|Räder|Ruote|Rodas
Entrée|Enter|Intro|Enter|Invio|Enter
La liste des véhicules ne se charge pas : {0}|The vehicle list won’t load: {0}|La lista de vehículos no se carga: {0}|Die Fahrzeugliste lädt nicht: {0}|La lista dei veicoli non si carica: {0}|A lista de veículos não carrega: {0}
de série|stock|de serie|serienmäßig|di serie|de série
Véhicules|Vehicles|Vehículos|Fahrzeuge|Veicoli|Veículos
Choisis un modèle : il apparaît devant toi.|Choose a model: it appears in front of you.|Elige un modelo: aparece delante de ti.|Wähle ein Modell: Es erscheint vor dir.|Scegli un modello: appare davanti a te.|Escolha um modelo: ele aparece na sua frente.
Chargement…|Loading…|Cargando…|Wird geladen…|Caricamento…|Carregando…
Spéciales|Specials|Especiales|Spezialfahrzeuge|Speciali|Especiais
Préparées pour les courses, les missions ou leurs propriétaires : on ne peut ni les acheter ni les commander.|Built for races, missions or their owners: they can’t be bought or ordered.|Preparados para carreras, misiones o sus dueños: no se pueden comprar ni encargar.|Für Rennen, Missionen oder ihre Besitzer gebaut: Man kann sie weder kaufen noch bestellen.|Preparate per gare, missioni o i loro proprietari: non si possono comprare né ordinare.|Preparados para corridas, missões ou seus donos: não podem ser comprados nem encomendados.
Retirer ceux que j’ai créés|Remove the ones I created|Quitar los que he creado|Meine erstellten entfernen|Rimuovi quelli creati da me|Remover os que eu criei
Enlève de la rue tous ceux que tu as fait apparaître.|Clears every one you spawned off the street.|Quita de la calle todos los que has hecho aparecer.|Entfernt alle von dir erzeugten Fahrzeuge von der Straße.|Toglie dalla strada tutti quelli che hai fatto apparire.|Tira da rua todos os que você fez aparecer.
Véhicules retirés.|Vehicles removed.|Vehículos quitados.|Fahrzeuge entfernt.|Veicoli rimossi.|Veículos removidos.
Choisis parmi ses #0 variantes.|Choose among its #0 variants.|Elige entre sus #0 variantes.|Wähle aus #0 Varianten.|Scegli tra le sue #0 varianti.|Escolha entre suas #0 variantes.
{0} pour le faire apparaître devant toi.|{0} to make it appear in front of you.|{0} para que aparezca delante de ti.|{0}, damit es vor dir erscheint.|{0} per farlo apparire davanti a te.|{0} para fazê-lo aparecer na sua frente.
{0}. {1} pour le faire apparaître.|{0}. {1} to spawn it.|{0}. {1} para que aparezca.|{0}. {1}, um es zu erzeugen.|{0}. {1} per farlo apparire.|{0}. {1} para fazê-lo aparecer.
{0} arrive…|{0} is on its way…|{0} está llegando…|{0} kommt…|{0} in arrivo…|{0} está chegando…
Pas assez de place ici : avance un peu.|Not enough room here: move forward a bit.|No hay sitio aquí: avanza un poco.|Hier ist zu wenig Platz: Geh ein Stück weiter.|Non c’è abbastanza spazio qui: avanza un po’.|Não há espaço aqui: avance um pouco.
Le jeu a déjà trop de monde à gérer : réessaie dans un moment.|The game already has too much to handle: try again in a moment.|El juego ya tiene demasiado que gestionar: inténtalo de nuevo en un momento.|Das Spiel ist gerade ausgelastet: Versuch es gleich noch einmal.|Il gioco ha già troppo da gestire: riprova tra poco.|O jogo já tem coisa demais para gerenciar: tente de novo daqui a pouco.
Le jeu n’a pas voulu de ce véhicule ici.|The game refused this vehicle here.|El juego no ha aceptado este vehículo aquí.|Das Spiel hat dieses Fahrzeug hier abgelehnt.|Il gioco non ha accettato questo veicolo qui.|O jogo não aceitou este veículo aqui.
Aucun véhicule à moins de dix mètres.|No vehicle within ten metres.|Ningún vehículo a menos de diez metros.|Kein Fahrzeug im Umkreis von zehn Metern.|Nessun veicolo entro dieci metri.|Nenhum veículo a menos de dez metros.
Néons avant|Front neons|Neones delanteros|Neons vorn|Neon anteriori|Neons dianteiros
Néons des côtés|Side neons|Neones laterales|Neons seitlich|Neon laterali|Neons laterais
Néons arrière|Rear neons|Neones traseros|Neons hinten|Neon posteriori|Neons traseiros
Ils s’allument avec les phares.|They light up with the headlights.|Se encienden con los faros.|Sie gehen mit den Scheinwerfern an.|Si accendono con i fari.|Acendem com os faróis.
Configuration drift|Drift setup|Configuración drift|Drift-Setup|Assetto drift|Configuração de drift
Aucune|None|Ninguna|Keine|Nessuna|Nenhuma
Aucun|None|Ninguno|Keine|Nessuno|Nenhum
aucune|none|ninguna|keine|nessuna|nenhuma
aucun|none|ninguno|keine|nessuno|nenhum
Les roues avant braquent bien plus. Jantes, suspensions et pneus ne changent pas.|The front wheels steer much further. Rims, suspension and tyres don’t change.|Las ruedas delanteras giran mucho más. Llantas, suspensión y neumáticos no cambian.|Die Vorderräder schlagen viel weiter ein. Felgen, Fahrwerk und Reifen bleiben gleich.|Le ruote anteriori sterzano molto di più. Cerchi, sospensioni e pneumatici non cambiano.|As rodas dianteiras esterçam bem mais. Rodas, suspensão e pneus não mudam.
En place|In place|En su sitio|Montiert|Montati|No lugar
Selon le modèle, certaines ne se détachent pas.|Depending on the model, some don’t come off.|Según el modelo, algunas no se sueltan.|Je nach Modell lassen sich manche nicht lösen.|A seconda del modello, alcuni non si staccano.|Dependendo do modelo, algumas não se soltam.
Pièce {0}|Part {0}|Pieza {0}|Teil {0}|Pezzo {0}|Peça {0}
Personnaliser|Customise|Personalizar|Anpassen|Personalizza|Personalizar
Recherche…|Searching…|Buscando…|Suche…|Ricerca…|Procurando…
Aucun véhicule ici|No vehicle here|Ningún vehículo aquí|Kein Fahrzeug hier|Nessun veicolo qui|Nenhum veículo aqui
Approche-toi d’un véhicule, ou monte dedans, puis {0}.|Go near a vehicle, or get in, then {0}.|Acércate a un vehículo o súbete, y luego {0}.|Geh zu einem Fahrzeug oder steig ein, dann {0}.|Avvicinati a un veicolo o sali, poi {0}.|Chegue perto de um veículo ou entre nele, depois {0}.
Monter dedans|Get in|Subirse|Einsteigen|Sali a bordo|Entrar
Prends le volant tout de suite.|Take the wheel right away.|Ponte al volante ahora mismo.|Setz dich sofort ans Steuer.|Mettiti subito al volante.|Assuma o volante agora mesmo.
Autres pièces|Other parts|Otras piezas|Weitere Teile|Altri pezzi|Outras peças
Celles que le jeu ne nomme pas.|The ones the game doesn’t name.|Las que el juego no nombra.|Die, die das Spiel nicht benennt.|Quelli che il gioco non nomina.|As que o jogo não nomeia.
Tenues complètes|Full setups|Conjuntos completos|Komplette Varianten|Allestimenti completi|Conjuntos completos
Toutes ses variantes, prêtes à conduire.|All its variants, ready to drive.|Todas sus variantes, listas para conducir.|Alle Varianten, fahrbereit.|Tutte le sue varianti, pronte da guidare.|Todas as variantes, prontas para dirigir.
Réparer et laver|Repair and wash|Reparar y lavar|Reparieren und waschen|Ripara e lava|Consertar e lavar
Plus un choc, plus une trace.|Not a dent, not a mark.|Ni un golpe, ni una marca.|Keine Beule, kein Fleck.|Niente più botte né segni.|Nem um amassado, nem uma marca.
Réparé et lavé.|Repaired and washed.|Reparado y lavado.|Repariert und gewaschen.|Riparato e lavato.|Consertado e lavado.
Remettre sur ses roues|Flip back onto its wheels|Ponerlo sobre sus ruedas|Zurück auf die Räder|Rimetti sulle ruote|Pôr de volta nas rodas
S’il est sur le toit ou sur le côté.|If it’s on its roof or side.|Si está volcado o de lado.|Wenn es auf dem Dach oder der Seite liegt.|Se è sul tetto o su un fianco.|Se estiver de teto ou de lado.
Annuler mes changements|Undo my changes|Deshacer mis cambios|Meine Änderungen verwerfen|Annulla le mie modifiche|Desfazer minhas mudanças
Il redevient comme en arrivant ici.|It goes back to how it was when you came in.|Vuelve a como estaba al entrar aquí.|Es wird wieder wie beim Öffnen dieses Menüs.|Torna com’era all’ingresso qui.|Volta a ser como quando você entrou aqui.
Supprimer ce véhicule|Delete this vehicle|Eliminar este vehículo|Dieses Fahrzeug löschen|Elimina questo veicolo|Excluir este veículo
Il disparaît de la rue.|It disappears from the street.|Desaparece de la calle.|Es verschwindet von der Straße.|Sparisce dalla strada.|Desaparece da rua.
Supprimer ?|Delete?|¿Eliminar?|Löschen?|Eliminare?|Excluir?
Non, le garder|No, keep it|No, conservarlo|Nein, behalten|No, tienilo|Não, manter
Oui, le supprimer|Yes, delete it|Sí, eliminarlo|Ja, löschen|Sì, eliminalo|Sim, excluir
Plusieurs couleurs|Several colours|Varios colores|Mehrere Farben|Più colori|Várias cores
D’origine|Stock|De serie|Original|Di serie|Original
{0} pour essayer, {1} pour tout voir.|{0} to try, {1} to see them all.|{0} para probar, {1} para verlo todo.|{0} zum Ausprobieren, {1} für alle.|{0} per provare, {1} per vedere tutto.|{0} para testar, {1} para ver tudo.
{0}. {1} pour la garder.|{0}. {1} to keep it.|{0}. {1} para conservarlo.|{0}. {1} zum Behalten.|{0}. {1} per tenerlo.|{0}. {1} para manter.
Déjà sur ton véhicule, à l’essai. {0} pour garder.|Already on your vehicle, as a trial. {0} to keep.|Ya está en tu vehículo, a prueba. {0} para conservar.|Schon zur Probe an deinem Fahrzeug. {0} zum Behalten.|Già sul tuo veicolo, in prova. {0} per tenere.|Já está no seu veículo, em teste. {0} para manter.
{0}. {1} pour la lui mettre.|{0}. {1} to apply it.|{0}. {1} para ponérselo.|{0}. {1} zum Anbringen.|{0}. {1} per applicarlo.|{0}. {1} para aplicar.
Couleur au hasard|Random colour|Color al azar|Zufällige Farbe|Colore casuale|Cor aleatória
#0 place|#0 seat|#0 plaza|#0 Sitz|#0 posto|#0 lugar
#0 places|#0 seats|#0 plazas|#0 Sitze|#0 posti|#0 lugares
#0 variantes|#0 variants|#0 variantes|#0 Varianten|#0 varianti|#0 variantes
#0 modèle|#0 model|#0 modelo|#0 Modell|#0 modello|#0 modelo
#0 modèles|#0 models|#0 modelos|#0 Modelle|#0 modelli|#0 modelos
Accélération|Acceleration|Aceleración|Beschleunigung|Accelerazione|Aceleração
Freinage|Braking|Frenado|Bremsen|Frenata|Frenagem
Adhérence|Grip|Agarre|Haftung|Aderenza|Aderência
Pas de photo|No photo|Sin foto|Kein Foto|Nessuna foto|Sem foto
mixte|mixed|mixto|gemischt|misto|misto
Déplacer|Move|Mover|Verschieben|Sposta|Mover
Tourner|Rotate|Girar|Drehen|Ruota|Girar
Outil de placement|Placement tool|Herramienta de colocación|Platzierungswerkzeug|Strumento di posizionamento|Ferramenta de posicionamento
Suit les axes de l’élément. Passer à ceux du monde (X)|Follows the element’s axes. Switch to world axes (X)|Sigue los ejes del elemento. Pasar a los del mundo (X)|Folgt den Achsen des Elements. Zu Weltachsen wechseln (X)|Segue gli assi dell’elemento. Passa a quelli del mondo (X)|Segue os eixos do elemento. Mudar para os do mundo (X)
Suit les axes du monde. Passer à ceux de l’élément (X)|Follows the world axes. Switch to the element’s (X)|Sigue los ejes del mundo. Pasar a los del elemento (X)|Folgt den Weltachsen. Zu Elementachsen wechseln (X)|Segue gli assi del mondo. Passa a quelli dell’elemento (X)|Segue os eixos do mundo. Mudar para os do elemento (X)
Ses axes|Own axes|Sus ejes|Eigene Achsen|Suoi assi|Eixos dele
Monde|World|Mundo|Welt|Mondo|Mundo
Mettre en pause (Espace)|Pause (Space)|Pausar (Espacio)|Pause (Leertaste)|Pausa (Spazio)|Pausar (Espaço)
Le fichier de ce clip n’existe plus.|This clip’s file no longer exists.|El archivo de este clip ya no existe.|Die Datei dieses Clips existiert nicht mehr.|Il file di questa clip non esiste più.|O arquivo deste clipe não existe mais.
Matières|Materials|Materiales|Materialien|Materiali|Materiais
Lunette|Rear window|Luneta|Heckscheibe|Lunotto|Vidro traseiro
Admission|Intake|Admisión|Ansaugung|Aspirazione|Admissão
Transmission|Transmission|Transmisión|Getriebe|Trasmissione|Transmissão
Becquet|Spoiler|Alerón|Spoiler|Spoiler|Spoiler
Moto|Motorbike|Moto|Motorrad|Moto|Moto
Préparation|Tuning kits|Preparación|Tuning-Kits|Elaborazione|Preparação
Garnitures|Trim|Molduras|Verkleidung|Finiture|Acabamentos
Équipement|Equipment|Equipamiento|Ausstattung|Equipaggiamento|Equipamento
Autoradio|Car stereo|Radio|Autoradio|Autoradio|Som automotivo
Klaxon|Horn|Claxon|Hupe|Clacson|Buzina
Ailes|Fenders|Aletas|Kotflügel|Parafanghi|Para-lamas
ailettes|canards|aletas|Canards|alette|aletas
garde-boue|mudguard|guardabarros|Schutzblech|parafango|para-lama
dossier|sissy bar|respaldo|Sissybar|schienale|encosto
Bavettes|Mudflaps|Faldillas|Schmutzfänger|Paraspruzzi|Para-barros
Sportives|Sports|Deportivos|Sportwagen|Sportive|Esportivos
Supercars|Supercars|Superdeportivos|Supersportwagen|Supercar|Supercarros
Muscle cars|Muscle cars|Muscle cars|Muscle-Cars|Muscle car|Muscle cars
Coupés|Coupés|Cupés|Coupés|Coupé|Cupês
Sportives anciennes|Sports classics|Deportivos clásicos|Klassische Sportwagen|Sportive d’epoca|Esportivos clássicos
Berlines|Sedans|Berlinas|Limousinen|Berline|Sedãs
Citadines|Compacts|Compactos|Kleinwagen|Citycar|Compactos
Cabriolets|Convertibles|Descapotables|Cabrios|Cabriolet|Conversíveis
Luxe|Luxury|De lujo|Luxus|Di lusso|De luxo
Anciennes|Classics|Clásicos|Oldtimer|D’epoca|Clássicos
Hot rods|Hot rods|Hot rods|Hot Rods|Hot rod|Hot rods
Quads|Quads|Quads|Quads|Quad|Quadriciclos
Police et secours|Police and emergency|Policía y emergencias|Polizei und Rettung|Polizia e soccorso|Polícia e resgate
Éclairage de scène|Stage light|Luz de escena|Bühnenlicht|Luce di scena|Luz de cena
Scène|Stage|Escena|Bühne|Scena|Cena
Lumière principale puissante|Powerful key light|Luz principal potente|Starkes Hauptlicht|Potente luce principale|Luz principal potente
Réflecteur|Reflector|Reflector|Reflektor|Riflettore|Refletor
Fait rebondir la lumière ambiante|Bounces the ambient light|Rebota la luz ambiente|Reflektiert das Umgebungslicht|Fa rimbalzare la luce ambientale|Rebate a luz ambiente
Flash|Flash|Flash|Blitz|Flash|Flash
Lumière centrée sur le sujet|Light centred on the subject|Luz centrada en el sujeto|Auf das Motiv zentriertes Licht|Luce centrata sul soggetto|Luz centrada no sujeito
Anneau lumineux|Ring light|Anillo de luz|Ringlicht|Anello luminoso|Anel de luz
Anneau|Ring|Anillo|Ring|Anello|Anel
Lumière vive et douce pour portrait|Bright, soft portrait light|Luz viva y suave para retrato|Helles, weiches Porträtlicht|Luce viva e morbida per ritratti|Luz viva e suave para retrato
Boîte à lumière|Softbox|Caja de luz|Softbox|Softbox|Softbox
Boîte|Softbox|Caja|Softbox|Softbox|Softbox
Pour une lumière diffuse|For diffuse light|Para una luz difusa|Für diffuses Licht|Per una luce diffusa|Para uma luz difusa
Ampoule|Bulb|Bombilla|Glühbirne|Lampadina|Lâmpada
Lumière omnidirectionnelle|Omnidirectional light|Luz omnidireccional|Rundum-Licht|Luce omnidirezionale|Luz omnidirecional
cette lumière|this light|esta luz|dieses Licht|questa luce|esta luz
la lumière|the light|la luz|das Licht|la luce|a luz
Lumière|Light|Luz|Licht|Luce|Luz
elle|it|ella|es|essa|ela
il|it|él|er|esso|ele
Place la tête de lecture sur cette lumière.|Put the playhead on this light.|Pon el cabezal sobre esta luz.|Setze den Abspielkopf auf dieses Licht.|Metti la testina su questa luce.|Coloque o cursor sobre esta luz.
{0} éclaire d’ici.|{0} lights from here.|{0} ilumina desde aquí.|{0} leuchtet von hier.|{0} illumina da qui.|{0} ilumina daqui.
Place la tête de lecture sur {0} : le point se pose là.|Put the playhead on {0}: the point goes there.|Pon el cabezal sobre {0}: el punto se coloca ahí.|Setze den Abspielkopf auf {0}: Dort wird der Punkt gesetzt.|Metti la testina su {0}: il punto va lì.|Coloque o cursor sobre {0}: o ponto entra ali.
Allume d’abord {0}.|Turn on {0} first.|Enciende primero {0}.|Schalte zuerst {0} ein.|Accendi prima {0}.|Ligue primeiro {0}.
Attends que le clip soit prêt.|Wait for the clip to be ready.|Espera a que el clip esté listo.|Warte, bis der Clip bereit ist.|Aspetta che la clip sia pronta.|Espere o clipe ficar pronto.
Il y a déjà un point ici : avance la tête de lecture.|There’s already a point here: move the playhead forward.|Ya hay un punto aquí: avanza el cabezal.|Hier ist schon ein Punkt: Rücke den Abspielkopf vor.|Qui c’è già un punto: avanza la testina.|Já existe um ponto aqui: avance o cursor.
Deuxième point posé : déplace ou règle {0}, {1} ira de l’un à l’autre.|Second point placed: move or adjust {0} and it will go from one to the other.|Segundo punto colocado: mueve o ajusta {0} e irá de uno a otro.|Zweiter Punkt gesetzt: Verschiebe oder verstelle {0}, dann geht es vom einen zum anderen.|Secondo punto posizionato: sposta o regola {0} e andrà da uno all’altro.|Segundo ponto colocado: mova ou ajuste {0} e irá de um ao outro.
Point posé.|Point placed.|Punto colocado.|Punkt gesetzt.|Punto posizionato.|Ponto colocado.
La tête de lecture est à la fin du film : recule-la, la lumière commence où elle est.|The playhead is at the end of the film: move it back, the light starts where it is.|El cabezal está al final de la película: retrocédelo, la luz empieza donde esté.|Der Abspielkopf steht am Filmende: Bewege ihn zurück, das Licht beginnt an seiner Position.|La testina è alla fine del film: portala indietro, la luce inizia da lì.|O cursor está no fim do filme: volte um pouco, a luz começa onde ele estiver.
{0} posée à partir de la tête de lecture.|{0} placed from the playhead.|{0}: colocada desde el cabezal.|{0} ab dem Abspielkopf gesetzt.|{0}: posizionata dalla testina.|{0}: colocada a partir do cursor.
{0} posé à partir de la tête de lecture. {1}|{0} placed from the playhead. {1}|{0}: colocado desde el cabezal. {1}|{0} ab dem Abspielkopf gesetzt. {1}|{0}: posizionato dalla testina. {1}|{0}: colocado a partir do cursor. {1}
{0} posée à partir de la tête de lecture. {1}|{0} placed from the playhead. {1}|{0}: colocada desde el cabezal. {1}|{0} ab dem Abspielkopf gesetzt. {1}|{0}: posizionata dalla testina. {1}|{0}: colocada a partir do cursor. {1}
En plein jour, monte l’intensité.|In full daylight, raise the intensity.|A plena luz del día, sube la intensidad.|Bei Tageslicht die Intensität erhöhen.|In pieno giorno, aumenta l’intensità.|Em plena luz do dia, aumente a intensidade.
{0} : la copie est posée à un mètre.|{0}: the copy is placed one metre away.|{0}: la copia está a un metro.|{0}: Die Kopie steht einen Meter daneben.|{0}: la copia è a un metro.|{0}: a cópia está a um metro.
Choisis d’abord quelqu’un ou un objet dans « Dans le film ».|First choose someone or an object in “In the film”.|Elige primero a alguien o un objeto en «En la película».|Wähle zuerst jemanden oder ein Objekt unter „Im Film“.|Scegli prima qualcuno o un oggetto in «Nel film».|Escolha primeiro alguém ou um objeto em “No filme”.
{0} est accroché à {1}.|{0} is attached to {1}.|{0}: enganchado a {1}.|{0} ist an {1} befestigt.|{0}: agganciato a {1}.|{0}: preso a {1}.
L’accrocher à…|Attach it to…|Engancharlo a…|Befestigen an…|Aggancialo a…|Prendê-lo a…
Choisis d’abord quoi éclairer dans « Dans le film ».|First choose what to light in “In the film”.|Elige primero qué iluminar en «En la película».|Wähle zuerst unter „Im Film“, was beleuchtet werden soll.|Scegli prima cosa illuminare in «Nel film».|Escolha primeiro o que iluminar em “No filme”.
Une lumière commence à la tête de lecture|A light starts at the playhead|Una luz empieza en el cabezal|Ein Licht beginnt am Abspielkopf|Una luce inizia alla testina|Uma luz começa no cursor
La lumière choisie se déplace (G) et se tourne (R) avec les poignées posées dessus. Le rond au bout du faisceau la dirige.|Move (G) and rotate (R) the selected light with the handles shown on it. The circle at the end of the beam aims it.|Mueve (G) y gira (R) la luz elegida con sus controles en la imagen. El círculo al final del haz la dirige.|Das gewählte Licht mit den Griffen im Bild verschieben (G) und drehen (R). Der Kreis am Ende des Strahls richtet es aus.|Sposta (G) e ruota (R) la luce scelta con le maniglie nell’immagine. Il cerchio in fondo al fascio la orienta.|Mova (G) e gire (R) a luz escolhida com as alças na imagem. O círculo no fim do feixe a direciona.
Lumières du film|Lights in the film|Luces de la película|Lichter im Film|Luci del film|Luzes do filme
Voir les lumières|Show the lights|Ver las luces|Lichter zeigen|Mostra le luci|Mostrar as luzes
Aucune : le film garde la lumière du jeu.|None: the film keeps the game’s lighting.|Ninguna: la película usa la luz del juego.|Keine: Der Film behält das Licht des Spiels.|Nessuna: il film tiene la luce del gioco.|Nenhuma: o filme mantém a luz do jogo.
Tonalité|Tone|Tonalidad|Farbton|Tonalità|Tonalidade
Portée|Range|Alcance|Reichweite|Portata|Alcance
Jusqu’où elle éclaire : le trait qui en sort dans l’image a cette longueur|How far it reaches: the line coming out of it in the picture has this length|Hasta dónde ilumina: la línea que sale de ella en la imagen tiene esa longitud|Wie weit es reicht: Die Linie im Bild hat diese Länge|Fin dove illumina: la linea che ne esce nell’immagine ha questa lunghezza|Até onde ilumina: a linha que sai dela na imagem tem esse comprimento
Atténuation|Falloff|Atenuación|Abfall|Attenuazione|Atenuação
Bord net à gauche, bord doux à droite|Hard edge on the left, soft edge on the right|Borde nítido a la izquierda, suave a la derecha|Links harte Kante, rechts weiche Kante|Bordo netto a sinistra, morbido a destra|Borda nítida à esquerda, suave à direita
Angle intérieur|Inner angle|Ángulo interior|Innerer Winkel|Angolo interno|Ângulo interno
Le cœur du faisceau, en pleine lumière|The heart of the beam, at full brightness|El corazón del haz, a plena luz|Der Kern des Strahls, volle Helligkeit|Il cuore del fascio, in piena luce|O centro do feixe, em plena luz
Angle extérieur|Outer angle|Ángulo exterior|Äußerer Winkel|Angolo esterno|Ângulo externo
Le bord du faisceau, où la lumière s’arrête|The edge of the beam, where the light stops|El borde del haz, donde termina la luz|Der Rand des Strahls, wo das Licht endet|Il bordo del fascio, dove la luce finisce|A borda do feixe, onde a luz termina
Inclinaison|Tilt|Inclinación|Neigung|Inclinazione|Inclinação
Faire pivoter|Pivot|Pivotar|Schwenken|Ruota|Girar
S’allume en|Turns on over|Se enciende en|Geht an in|Si accende in|Acende em
S’éteint en|Turns off over|Se apaga en|Geht aus in|Si spegne in|Apaga em
Pour un autre objet, véhicule ou personnage, clique-le dans « Dans le film ».|For another object, vehicle or character, click it in “In the film”.|Para otro objeto, vehículo o personaje, haz clic en él en «En la película».|Für ein anderes Objekt, Fahrzeug oder eine andere Figur klicke sie unter „Im Film“ an.|Per un altro oggetto, veicolo o personaggio, cliccalo in «Nel film».|Para outro objeto, veículo ou personagem, clique nele em “No filme”.
Allumée|On|Encendida|An|Accesa|Acesa
Accrochée|Attached to|Enganchada|Befestigt|Agganciata|Presa
Tournée|Aimed|Orientada|Ausrichtung|Orientata|Virada
Librement|Freely|Libremente|Frei|Liberamente|Livremente
Vers un sujet|At a subject|Hacia un sujeto|Auf ein Motiv|Verso un soggetto|Para um sujeito
Éclaire|Lights|Ilumina|Beleuchtet|Illumina|Ilumina
En allure fluide, elle démarre et s’arrête doucement au premier et au dernier point.|With fluid motion, it starts and stops gently at the first and last points.|Con ritmo fluido, arranca y se detiene suavemente en el primer y el último punto.|Bei fließender Bewegung startet und stoppt es sanft am ersten und letzten Punkt.|Con andamento fluido, parte e si ferma dolcemente al primo e all’ultimo punto.|No ritmo fluido, começa e para suavemente no primeiro e no último ponto.
Ajoute un deuxième point pour la faire bouger ou changer de couleur.|Add a second point to make it move or change colour.|Añade un segundo punto para que se mueva o cambie de color.|Füge einen zweiten Punkt hinzu, damit es sich bewegt oder die Farbe ändert.|Aggiungi un secondo punto per farla muovere o cambiare colore.|Adicione um segundo ponto para fazê-la se mover ou mudar de cor.
La lumière prend la place de ton regard|The light takes your viewpoint|La luz se pone en tu punto de vista|Das Licht nimmt deinen Blickpunkt ein|La luce prende il tuo punto di vista|A luz assume seu ponto de vista
Mettre là d’où je regarde|Put at my viewpoint|Poner desde donde miro|An meinen Blickpunkt setzen|Metti nel mio punto di vista|Pôr de onde estou olhando
Pour la faire bouger ou changer de couleur : avance la tête de lecture, ajoute un point avec +, puis déplace ou règle la lumière.|To make it move or change colour: move the playhead forward, add a point with +, then move or adjust the light.|Para que se mueva o cambie de color: avanza el cabezal, añade un punto con + y mueve o ajusta la luz.|Damit es sich bewegt oder die Farbe ändert: Abspielkopf vorrücken, mit + einen Punkt hinzufügen, dann das Licht verschieben oder einstellen.|Per farla muovere o cambiare colore: avanza la testina, aggiungi un punto con +, poi sposta o regola la luce.|Para fazê-la se mover ou mudar de cor: avance o cursor, adicione um ponto com + e mova ou ajuste a luz.
Éclairer|Light it|Iluminar|Beleuchten|Illumina|Iluminar
Nouvelle lumière accrochée à {0} et tournée vers lui|New light attached to {0} and aimed at it|Nueva luz enganchada a {0} y dirigida hacia él|Neues Licht, an {0} befestigt und darauf gerichtet|Nuova luce agganciata a {0} e puntata verso di lui|Nova luz presa a {0} e virada para ele
Tourner {0} vers lui|Aim {0} at it|Girar {0} hacia él|{0} darauf richten|Punta {0} verso di lui|Virar {0} para ele
éteinte|off|apagada|aus|spenta|apagada
allumée|on|encendida|an|accesa|acesa
Grand bleu|Clear blue|Cielo azul|Strahlend blau|Cielo blu|Céu azul
Ensoleillé|Sunny|Soleado|Sonnig|Soleggiato|Ensolarado
Dégagé|Clear|Despejado|Klar|Sereno|Limpo
Quelques nuages|Scattered clouds|Algunas nubes|Leicht bewölkt|Qualche nuvola|Algumas nuvens
Nuageux|Cloudy|Nublado|Bewölkt|Nuvoloso|Nublado
Couvert|Overcast|Cubierto|Bedeckt|Coperto|Encoberto
Ciel lourd|Heavy sky|Cielo cargado|Schwerer Himmel|Cielo pesante|Céu carregado
Brume de chaleur|Heat haze|Calima|Hitzedunst|Foschia da calore|Névoa de calor
Brume|Mist|Bruma|Dunst|Foschia|Névoa
Brouillard|Fog|Niebla|Nebel|Nebbia|Neblina
Brouillard épais|Thick fog|Niebla densa|Dichter Nebel|Nebbia fitta|Neblina densa
Bruine|Drizzle|Llovizna|Nieselregen|Pioviggine|Garoa
Pluie|Rain|Lluvia|Regen|Pioggia|Chuva
Forte pluie|Heavy rain|Lluvia fuerte|Starkregen|Pioggia forte|Chuva forte
Orage|Thunderstorm|Tormenta|Gewitter|Temporale|Tempestade
Tempête tropicale|Tropical storm|Tormenta tropical|Tropensturm|Tempesta tropicale|Tempestade tropical
Ouragan|Hurricane|Huracán|Hurrikan|Uragano|Furacão
Neige|Snow|Nieve|Schnee|Neve|Neve
Même heure et même météo sur tous les morceaux.|Same time and weather on every piece.|Misma hora y mismo tiempo en todos los fragmentos.|Gleiche Uhrzeit und gleiches Wetter auf allen Abschnitten.|Stessa ora e stesso meteo su tutti i pezzi.|Mesma hora e mesmo clima em todos os trechos.
Tous les morceaux reprennent leur heure et leur météo d’origine.|Every piece goes back to its original time and weather.|Todos los fragmentos recuperan su hora y su tiempo originales.|Alle Abschnitte erhalten ihre ursprüngliche Uhrzeit und ihr Wetter zurück.|Tutti i pezzi tornano all’ora e al meteo originali.|Todos os trechos voltam à hora e ao clima originais.
L’heure et la météo du film|Time and weather of the film|La hora y el tiempo de la película|Uhrzeit und Wetter des Films|Ora e meteo del film|A hora e o clima do filme
Pose un clip dans le film : tu pourras changer son heure et sa météo ici.|Place a clip in the film: you can change its time and weather here.|Pon un clip en la película: aquí podrás cambiar su hora y su tiempo.|Füge einen Clip in den Film ein: Hier kannst du dann Uhrzeit und Wetter ändern.|Metti una clip nel film: qui potrai cambiarne ora e meteo.|Coloque um clipe no filme: aqui você poderá mudar a hora e o clima.
Morceau {0} sur {1} : {2}|Piece {0} of {1}: {2}|Fragmento {0} de {1}: {2}|Abschnitt {0} von {1}: {2}|Pezzo {0} di {1}: {2}|Trecho {0} de {1}: {2}
Pour ce clip|For this clip|Para este clip|Für diesen Clip|Per questa clip|Para este clipe
Heures|Hours|Horas|Stunden|Ore|Horas
Minutes|Minutes|Minutos|Minuten|Minuti|Minutos
Heure|Time|Hora|Uhrzeit|Ora|Hora
Heure de la journée|Time of day|Hora del día|Tageszeit|Ora del giorno|Hora do dia
Traces de pneus|Tyre marks|Marcas de neumáticos|Reifenspuren|Segni di pneumatici|Marcas de pneus
Force des traces de pneus|Tyre mark strength|Intensidad de las marcas de neumáticos|Stärke der Reifenspuren|Intensità dei segni di pneumatici|Intensidade das marcas de pneus
Météo|Weather|Tiempo|Wetter|Meteo|Clima
Revenir à l’enregistrement|Back to the recording|Volver a la grabación|Zurück zur Aufnahme|Torna alla registrazione|Voltar à gravação
heure de l’enregistrement|recording time|hora de la grabación|Uhrzeit der Aufnahme|ora della registrazione|hora da gravação
du début à la fin|from start to finish|de principio a fin|von Anfang bis Ende|dall’inizio alla fine|do início ao fim
au début du morceau|at the start of the piece|al inicio del fragmento|am Anfang des Abschnitts|all’inizio del pezzo|no início do trecho
Figer l’heure|Freeze the time|Congelar la hora|Uhrzeit einfrieren|Blocca l’ora|Congelar a hora
Le soleil ne bouge pas pendant le morceau.|The sun doesn’t move during the piece.|El sol no se mueve durante el fragmento.|Die Sonne bewegt sich während des Abschnitts nicht.|Il sole non si muove durante il pezzo.|O sol não se move durante o trecho.
L’heure avance avec le clip : une demi-minute dans le jeu par seconde.|Time moves on with the clip: half an in-game minute per second.|La hora avanza con el clip: medio minuto de juego por segundo.|Die Zeit läuft mit dem Clip: eine halbe Spielminute pro Sekunde.|L’ora avanza con la clip: mezzo minuto di gioco al secondo.|A hora avança com o clipe: meio minuto do jogo por segundo.
Pour tout le film. Tout à gauche, ce sont celles du jeu. Vers la droite, la gomme laissée sur la route est plus foncée ; dans l’herbe et la terre, rien ne change.|For the whole film. All the way left, they are the game’s own. Further right, the rubber left on the road gets darker; on grass and dirt, nothing changes.|Para toda la película. A la izquierda del todo, son las del juego. Hacia la derecha, la goma que queda en la carretera es más oscura; en la hierba y la tierra no cambia nada.|Für den ganzen Film. Ganz links sind es die des Spiels. Nach rechts wird der Gummi auf der Straße dunkler; auf Gras und Erde ändert sich nichts.|Per tutto il film. Tutto a sinistra sono quelli del gioco. Verso destra la gomma lasciata sulla strada è più scura; su erba e terra non cambia nulla.|Para o filme todo. Totalmente à esquerda, são as do jogo. Para a direita, a borracha deixada na estrada fica mais escura; na grama e na terra, nada muda.
comme dans le jeu|as in the game|como en el juego|wie im Spiel|come nel gioco|como no jogo
De l’enregistrement|From the recording|De la grabación|Aus der Aufnahme|Dalla registrazione|Da gravação
Flocons|Flakes|Copos|Flocken|Fiocchi|Flocos
Sol enneigé|Snowy ground|Suelo nevado|Schneebedeckter Boden|Terreno innevato|Chão com neve
La neige couvre le sol et les plantes, par n’importe quelle météo. En dessous de 60 %, le bitume et l’herbe réapparaissent par plaques ; au-dessus de 80 %, les arbres et les murs givrent.|Snow covers the ground and plants, in any weather. Below 60%, tarmac and grass show through in patches; above 80%, trees and walls frost over.|La nieve cubre el suelo y las plantas, con cualquier tiempo. Por debajo del 60 %, el asfalto y la hierba reaparecen a trozos; por encima del 80 %, los árboles y los muros se escarchan.|Schnee bedeckt Boden und Pflanzen, bei jedem Wetter. Unter 60 % kommen Asphalt und Gras stellenweise durch, über 80 % bereifen Bäume und Mauern.|La neve copre il terreno e le piante, con qualsiasi meteo. Sotto il 60 % asfalto ed erba riappaiono a chiazze; sopra l’80 % alberi e muri si coprono di brina.|A neve cobre o chão e as plantas, em qualquer clima. Abaixo de 60 %, o asfalto e a grama reaparecem em partes; acima de 80 %, árvores e paredes ficam com geada.
Épaisseur|Thickness|Espesor|Dicke|Spessore|Espessura
Appliquer à tous les morceaux|Apply to every piece|Aplicar a todos los fragmentos|Auf alle Abschnitte anwenden|Applica a tutti i pezzi|Aplicar a todos os trechos
Masquer les marques de rythme|Hide the beat marks|Ocultar las marcas de ritmo|Taktmarken ausblenden|Nascondi i segni di ritmo|Ocultar as marcas de ritmo
Montrer les marques de rythme|Show the beat marks|Mostrar las marcas de ritmo|Taktmarken zeigen|Mostra i segni di ritmo|Mostrar as marcas de ritmo
Place la tête de lecture sur la musique pour y poser une marque.|Put the playhead on the music to place a mark.|Pon el cabezal sobre la música para colocar una marca.|Setze den Abspielkopf auf die Musik, um eine Marke zu setzen.|Metti la testina sulla musica per mettere un segno.|Coloque o cursor sobre a música para pôr uma marca.
Importe d’abord une musique.|Import some music first.|Importa primero una música.|Importiere zuerst Musik.|Importa prima una musica.|Importe primeiro uma música.
Toutes les marques de cette musique sont supprimées. Ctrl+Z pour revenir.|All marks of this music are deleted. Ctrl+Z to undo.|Se han eliminado todas las marcas de esta música. Ctrl+Z para deshacer.|Alle Marken dieser Musik sind gelöscht. Strg+Z macht es rückgängig.|Tutti i segni di questa musica sono eliminati. Ctrl+Z per annullare.|Todas as marcas desta música foram excluídas. Ctrl+Z para desfazer.
Aucune marque de rythme : monte la sensibilité, ou pose-les à la main avec N.|No beat marks: raise the sensitivity, or place them by hand with N.|No hay marcas de ritmo: sube la sensibilidad o ponlas a mano con N.|Keine Taktmarken: Erhöhe die Empfindlichkeit oder setze sie von Hand mit N.|Nessun segno di ritmo: alza la sensibilità o mettili a mano con N.|Nenhuma marca de ritmo: aumente a sensibilidade ou ponha à mão com N.
Importe d’abord une musique : ses basses se repèrent toutes seules.|Import some music first: its bass hits are found automatically.|Importa primero una música: sus graves se detectan solos.|Importiere zuerst Musik: Ihre Bässe werden automatisch erkannt.|Importa prima una musica: i suoi bassi si trovano da soli.|Importe primeiro uma música: os graves são detectados sozinhos.
Tes coupes sont déjà sur le rythme.|Your cuts are already on the beat.|Tus cortes ya van al ritmo.|Deine Schnitte liegen schon im Takt.|I tuoi tagli sono già a ritmo.|Seus cortes já estão no ritmo.
{0} sur le rythme. Ctrl+Z pour revenir.|{0} on the beat. Ctrl+Z to undo.|{0} al ritmo. Ctrl+Z para deshacer.|{0} im Takt. Strg+Z macht es rückgängig.|{0} a ritmo. Ctrl+Z per annullare.|{0} no ritmo. Ctrl+Z para desfazer.
Le montage|The edit|El montaje|Der Schnitt|Il montaggio|A edição
#0 coupe|#0 cut|#0 corte|#0 Schnitt|#0 taglio|#0 corte
#0 coupes|#0 cuts|#0 cortes|#0 Schnitte|#0 tagli|#0 cortes
#0 caméra|#0 camera|#0 cámara|#0 Kamera|#0 camera|#0 câmera
#0 caméras|#0 cameras|#0 cámaras|#0 Kameras|#0 camere|#0 câmeras
{0} et {1}|{0} and {1}|{0} y {1}|{0} und {1}|{0} e {1}|{0} e {1}
Aucune marque à couper dans tes clips.|No mark to cut at in your clips.|No hay ninguna marca que cortar en tus clips.|Keine Marke zum Schneiden in deinen Clips.|Nessun segno da tagliare nelle tue clip.|Nenhuma marca para cortar nos seus clipes.
Pose d’abord une caméra dans le film.|Place a camera in the film first.|Pon primero una cámara en la película.|Füge zuerst eine Kamera in den Film ein.|Metti prima una camera nel film.|Coloque primeiro uma câmera no filme.
Aucune marque à couper dans tes caméras.|No mark to cut at in your cameras.|No hay ninguna marca que cortar en tus cámaras.|Keine Marke zum Schneiden in deinen Kameras.|Nessun segno da tagliare nelle tue camere.|Nenhuma marca para cortar nas suas câmeras.
« {0} » se prépare encore.|“{0}” is still being prepared.|«{0}» aún se está preparando.|„{0}“ wird noch vorbereitet.|«{0}» si sta ancora preparando.|“{0}” ainda está sendo preparada.
Ce son n’a pas pu être importé : {0}.|This sound couldn’t be imported: {0}.|No se ha podido importar este sonido: {0}.|Dieser Ton konnte nicht importiert werden: {0}.|Impossibile importare questo suono: {0}.|Não foi possível importar este som: {0}.
« {0} » est dans le film.|“{0}” is in the film.|«{0}» está en la película.|„{0}“ ist im Film.|«{0}» è nel film.|“{0}” está no filme.
Cette musique est dans ton film : retire-la d’abord de la table de montage.|This music is in your film: remove it from the timeline first.|Esta música está en tu película: quítala antes de la línea de tiempo.|Diese Musik ist in deinem Film: Entferne sie zuerst aus der Zeitleiste.|Questa musica è nel tuo film: toglila prima dalla timeline.|Esta música está no seu filme: remova-a primeiro da linha do tempo.
Cette musique sert dans le projet « {0} ».|This music is used in the project “{0}”.|Esta música se usa en el proyecto «{0}».|Diese Musik wird im Projekt „{0}“ verwendet.|Questa musica è usata nel progetto «{0}».|Esta música é usada no projeto “{0}”.
Place la tête de lecture au milieu de la musique pour la couper.|Put the playhead in the middle of the music to cut it.|Pon el cabezal en medio de la música para cortarla.|Setze den Abspielkopf in die Mitte der Musik, um sie zu schneiden.|Metti la testina in mezzo alla musica per tagliarla.|Coloque o cursor no meio da música para cortá-la.
La musique est coupée en deux.|The music is cut in two.|La música está cortada en dos.|Die Musik ist geteilt.|La musica è tagliata in due.|A música foi cortada em duas.
Fichier introuvable|File not found|Archivo no encontrado|Datei nicht gefunden|File non trovato|Arquivo não encontrado
Importer une musique : ses basses se repèrent toutes seules|Import music: its bass hits are found automatically|Importar una música: sus graves se detectan solos|Musik importieren: Ihre Bässe werden automatisch erkannt|Importa una musica: i suoi bassi si trovano da soli|Importar uma música: os graves são detectados sozinhos
#0 marques|#0 marks|#0 marcas|#0 Marken|#0 segni|#0 marcas
#0 marque|#0 mark|#0 marca|#0 Marke|#0 segno|#0 marca
une marque|one mark|una marca|eine Marke|un segno|uma marca
Ses basses se repèrent toutes seules|Its bass hits are found automatically|Sus graves se detectan solos|Ihre Bässe werden automatisch erkannt|I suoi bassi si trovano da soli|Os graves são detectados sozinhos
Importer une musique|Import music|Importar una música|Musik importieren|Importa una musica|Importar uma música
« {0} » : lecture et recherche des basses|“{0}”: reading it and finding the bass|«{0}»: leyendo y buscando los graves|„{0}“: wird gelesen, Bässe werden gesucht|«{0}»: lettura e ricerca dei bassi|“{0}”: lendo e procurando os graves
La poser dans le film|Place it in the film|Ponerla en la película|In den Film einfügen|Mettila nel film|Colocar no filme
La mettre à la corbeille|Move it to the recycle bin|Enviarla a la papelera|In den Papierkorb legen|Spostala nel cestino|Mover para a lixeira
Mettre à la corbeille|Move to the recycle bin|Enviar a la papelera|In den Papierkorb|Sposta nel cestino|Mover para a lixeira
MP3, WAV, M4A, FLAC, OGG, ou le son d’une vidéo.|MP3, WAV, M4A, FLAC, OGG, or a video’s sound.|MP3, WAV, M4A, FLAC, OGG o el sonido de un vídeo.|MP3, WAV, M4A, FLAC, OGG oder der Ton eines Videos.|MP3, WAV, M4A, FLAC, OGG o l’audio di un video.|MP3, WAV, M4A, FLAC, OGG ou o som de um vídeo.
Son des clips|Clip sound|Sonido de clips|Ton der Clips|Audio delle clip|Som dos clipes
Retirer du film (Suppr)|Remove from the film (Del)|Quitar de la película (Supr)|Aus dem Film entfernen (Entf)|Togli dal film (Canc)|Remover do filme (Del)
Le fichier de cette musique n’est plus dans le dossier de ViceCut. Importe-la de nouveau.|This music’s file is no longer in ViceCut’s folder. Import it again.|El archivo de esta música ya no está en la carpeta de ViceCut. Impórtala de nuevo.|Die Datei dieser Musik ist nicht mehr im ViceCut-Ordner. Importiere sie neu.|Il file di questa musica non è più nella cartella di ViceCut. Importala di nuovo.|O arquivo desta música não está mais na pasta do ViceCut. Importe-a de novo.
Lecture de la musique|Reading the music|Leyendo la música|Musik wird gelesen|Lettura della musica|Lendo a música
Rythme|Beat|Ritmo|Takt|Ritmo|Ritmo
Poser une marque à la tête de lecture, ou retirer celle qui y est (N)|Place a mark at the playhead, or remove the one there (N)|Poner una marca en el cabezal, o quitar la que hay (N)|Marke am Abspielkopf setzen oder die vorhandene entfernen (N)|Metti un segno alla testina, o togli quello che c’è (N)|Pôr uma marca no cursor, ou remover a que está lá (N)
Poser ou retirer ici|Place or remove here|Poner o quitar aquí|Hier setzen oder entfernen|Metti o togli qui|Pôr ou remover aqui
Caler mes coupes|Snap my cuts|Ajustar mis cortes|Schnitte anpassen|Allinea i miei tagli|Alinhar meus cortes
Montrer les marques|Show the marks|Mostrar las marcas|Marken zeigen|Mostra i segni|Mostrar as marcas
Masquées, elles restent là pour « Caler mes coupes » et « Couper à chaque marque », mais plus rien ne s’y aimante.|Hidden, they still work for “Snap my cuts” and “Cut at each mark”, but nothing snaps to them any more.|Ocultas, siguen sirviendo para «Ajustar mis cortes» y «Cortar en cada marca», pero ya nada se imanta a ellas.|Ausgeblendet gelten sie weiter für „Schnitte anpassen“ und „An jeder Marke schneiden“, aber nichts rastet mehr an ihnen ein.|Nascosti, valgono ancora per «Allinea i miei tagli» e «Taglia a ogni segno», ma niente vi si aggancia più.|Ocultas, continuam valendo para “Alinhar meus cortes” e “Cortar em cada marca”, mas nada mais se prende a elas.
Sensibilité|Sensitivity|Sensibilidad|Empfindlichkeit|Sensibilità|Sensibilidade
Garder|Keep|Conservar|Behalten|Tieni|Manter
Toutes|All|Todas|Alle|Tutti|Todas
#0 sur 2|#0 in 2|#0 de 2|jede 2.|#0 su 2|#0 em 2
#0 sur 4|#0 in 4|#0 de 4|jede 4.|#0 su 4|#0 em 4
Commencer à la basse suivante|Start on the next bass hit|Empezar en el siguiente grave|Beim nächsten Bass beginnen|Inizia dal basso successivo|Começar no próximo grave
Marque précédente (Maj B)|Previous mark (Shift B)|Marca anterior (Mayús B)|Vorherige Marke (Umschalt B)|Segno precedente (Maiusc B)|Marca anterior (Shift B)
Marque {0} sur {1}|Mark {0} of {1}|Marca {0} de {1}|Marke {0} von {1}|Segno {0} di {1}|Marca {0} de {1}
Marque suivante (B)|Next mark (B)|Marca siguiente (B)|Nächste Marke (B)|Segno successivo (B)|Próxima marca (B)
Retrouver les basses|Find the bass again|Volver a buscar los graves|Bässe neu suchen|Ritrova i bassi|Encontrar os graves de novo
Supprimer toutes les marques|Delete all marks|Eliminar todas las marcas|Alle Marken löschen|Elimina tutti i segni|Excluir todas as marcas
Chaque basse de la musique reçoit une marque. La tête de lecture, les coupes, les caméras et les effets s’y aimantent. À la main : la touche N, même pendant la lecture pour battre la mesure, ou un double-clic sur la musique. Les tiennes ont une tête ronde. Refaire le même geste sur une marque la retire.|Every bass hit in the music gets a mark. The playhead, cuts, cameras and effects snap to them. By hand: the N key, even during playback to tap the beat, or a double-click on the music. Yours have a round head. Doing the same on a mark removes it.|Cada grave de la música recibe una marca. El cabezal, los cortes, las cámaras y los efectos se imantan a ellas. A mano: la tecla N, incluso durante la reproducción para marcar el compás, o un doble clic en la música. Las tuyas tienen la cabeza redonda. Repetir el gesto sobre una marca la quita.|Jeder Bassschlag der Musik bekommt eine Marke. Abspielkopf, Schnitte, Kameras und Effekte rasten daran ein. Von Hand: Taste N, auch beim Abspielen im Takt, oder Doppelklick auf die Musik. Deine haben einen runden Kopf. Dieselbe Aktion auf einer Marke entfernt sie.|Ogni basso della musica riceve un segno. La testina, i tagli, le camere e gli effetti vi si agganciano. A mano: il tasto N, anche durante la riproduzione per battere il tempo, o un doppio clic sulla musica. I tuoi hanno la testa rotonda. Rifare lo stesso gesto su un segno lo toglie.|Cada grave da música recebe uma marca. O cursor, os cortes, as câmeras e os efeitos se prendem a elas. À mão: a tecla N, mesmo durante a reprodução para marcar o tempo, ou um duplo clique na música. As suas têm a cabeça redonda. Repetir o gesto sobre uma marca a remove.
Couper à chaque marque|Cut at each mark|Cortar en cada marca|An jeder Marke schneiden|Taglia a ogni segno|Cortar em cada marca
Les caméras|The cameras|Las cámaras|Die Kameras|Le camere|As câmeras
Une coupe par marque. L’image ne change pas : il reste à retirer, déplacer ou régler les morceaux que tu veux.|One cut per mark. The picture doesn’t change: you then remove, move or adjust the pieces you want.|Un corte por marca. La imagen no cambia: luego quita, mueve o ajusta los fragmentos que quieras.|Ein Schnitt pro Marke. Das Bild ändert sich nicht: Danach entfernst, verschiebst oder änderst du die Abschnitte nach Wunsch.|Un taglio per segno. L’immagine non cambia: poi togli, sposta o regola i pezzi che vuoi.|Um corte por marca. A imagem não muda: depois é só remover, mover ou ajustar os trechos que quiser.
Le volume de tout ce que l’on entend dans les clips, pour tout le film.|The volume of everything you hear in the clips, for the whole film.|El volumen de todo lo que se oye en los clips, para toda la película.|Die Lautstärke von allem, was in den Clips zu hören ist, für den ganzen Film.|Il volume di tutto ciò che si sente nelle clip, per tutto il film.|O volume de tudo o que se ouve nos clipes, no filme inteiro.
Se pose sur la piste des effets, de la tête de lecture à la fin de la musique. Tu peux ensuite le déplacer, le raccourcir et le doser.|Goes on the effects track, from the playhead to the end of the music. You can then move it, shorten it and set its amount.|Se coloca en la pista de efectos, del cabezal al final de la música. Después puedes moverlo, acortarlo y dosificarlo.|Kommt auf die Effektspur, vom Abspielkopf bis zum Ende der Musik. Danach kannst du ihn verschieben, kürzen und dosieren.|Va sulla traccia degli effetti, dalla testina alla fine della musica. Poi puoi spostarlo, accorciarlo e dosarlo.|Entra na faixa de efeitos, do cursor até o fim da música. Depois você pode movê-lo, encurtá-lo e dosá-lo.
{0} posé sur la musique.|{0} placed on the music.|{0}: colocado en la música.|{0} auf die Musik gelegt.|{0}: messo sulla musica.|{0}: colocado na música.
Pare-brise de moto|Bike windscreen|Parabrisas de moto|Motorradscheibe|Parabrezza moto|Para-brisa de moto
noir|black|negro|schwarz|nero|preto
blanc|white|blanco|weiß|bianco|branco
gris clair|light grey|gris claro|hellgrau|grigio chiaro|cinza-claro
gris|grey|gris|grau|grigio|cinza
gris foncé|dark grey|gris oscuro|dunkelgrau|grigio scuro|cinza-escuro
beige|beige|beis|beige|beige|bege
brun|brown|marrón|braun|marrone|marrom
brun foncé|dark brown|marrón oscuro|dunkelbraun|marrone scuro|marrom-escuro
rouge|red|rojo|rot|rosso|vermelho
orange|orange|naranja|orange|arancione|laranja
jaune|yellow|amarillo|gelb|giallo|amarelo
vert|green|verde|grün|verde|verde
turquoise|turquoise|turquesa|türkis|turchese|turquesa
bleu|blue|azul|blau|blu|azul
violet|purple|violeta|violett|viola|roxo
rose|pink|rosa|rosa|rosa|rosa
rosé|pinkish|rosado|rosé|rosato|rosado
doré|golden|dorado|golden|dorato|dourado
gris {0}|{0} grey|gris {0}|{0}-grau|grigio {0}|cinza {0}
{0} foncé|dark {0}|{0} oscuro|dunkel{0}|{0} scuro|{0}-escuro
{0} clair|light {0}|{0} claro|hell{0}|{0} chiaro|{0}-claro
Le jeu ne l’a pas remis dans la scène|The game didn’t put it back in the scene|El juego no lo ha devuelto a la escena|Das Spiel hat es nicht wieder in die Szene gesetzt|Il gioco non l’ha rimesso nella scena|O jogo não o recolocou na cena
Celui de la ville|The city’s own|El de la ciudad|Das aus der Stadt|Quello della città|O da cidade
Une copie|A copy|Una copia|Eine Kopie|Una copia|Uma cópia
Pas là à cet instant|Not there at this moment|No está en este instante|In diesem Moment nicht da|Non presente in questo istante|Não está neste instante
#0 km/h|#0 km/h|#0 km/h|#0 km/h|#0 km/h|#0 km/h
Mort|Dead|Muerto|Tot|Morto|Morto
à terre|on the ground|en el suelo|am Boden|a terra|no chão
#0 ouverte ou brisée|#0 open or broken|#0 abierta o rota|#0 offen oder zerbrochen|#0 aperta o rotta|#0 aberta ou quebrada
#0 ouvertes ou brisées|#0 open or broken|#0 abiertas o rotas|#0 offen oder zerbrochen|#0 aperte o rotte|#0 abertas ou quebradas
#0 ouverte|#0 open|#0 abierta|#0 offen|#0 aperta|#0 aberta
#0 ouvertes|#0 open|#0 abiertas|#0 offen|#0 aperte|#0 abertas
#0 brisée|#0 broken|#0 rota|#0 zerbrochen|#0 rotta|#0 quebrada
#0 brisées|#0 broken|#0 rotas|#0 zerbrochen|#0 rotte|#0 quebradas
#0 arrachée|#0 torn off|#0 arrancada|#0 abgerissen|#0 strappata|#0 arrancada
#0 arrachées|#0 torn off|#0 arrancadas|#0 abgerissen|#0 strappate|#0 arrancadas
entières|intact|enteras|unbeschädigt|intatti|inteiros
brisée|broken|rota|zerbrochen|rotta|quebrada
ouverte|open|abierta|offen|aperta|aberta
Arme|Weapon|Arma|Waffe|Arma|Arma
Ton personnage|Your character|Tu personaje|Deine Figur|Il tuo personaggio|Seu personagem
ton personnage|your character|tu personaje|deine Figur|il tuo personaggio|seu personagem
Animal|Animal|Animal|Tier|Animale|Animal
Personnage|Character|Personaje|Figur|Personaggio|Personagem
Véhicule|Vehicle|Vehículo|Fahrzeug|Veicolo|Veículo
Objet|Object|Objeto|Objekt|Oggetto|Objeto
personne|person|persona|Person|persona|pessoa
véhicule|vehicle|vehículo|Fahrzeug|veicolo|veículo
caméra|camera|cámara|Kamera|camera|câmera
Tenue par|Held by|Sujeta por|Gehalten von|Tenuta da|Segurada por
Numéro de l’arme|Weapon number|Número del arma|Waffennummer|Numero dell’arma|Número da arma
Conduit|Drives|Conduce|Fährt|Guida|Dirige
Passager de|Passenger in|Pasajero de|Mitfahrer in|Passeggero di|Passageiro de
Arme en main|Weapon in hand|Arma en mano|Waffe in der Hand|Arma in mano|Arma na mão
Vie|Health|Vida|Leben|Vita|Vida
Au volant|At the wheel|Al volante|Am Steuer|Al volante|Ao volante
À bord|On board|A bordo|An Bord|A bordo|A bordo
Porté par|Carried by|Llevado por|Getragen von|Portato da|Carregado por
Place dans le monde|Place in the world|Lugar en el mundo|Ort in der Welt|Posto nel mondo|Lugar no mundo
Position|Position|Posición|Position|Posizione|Posição
Dans les fichiers du jeu|In the game files|En los archivos del juego|In den Spieldateien|Nei file del gioco|Nos arquivos do jogo
Nom|Name|Nombre|Name|Nome|Nome
Hash du modèle|Model hash|Hash del modelo|Modell-Hash|Hash del modello|Hash do modelo
Version|Version|Versión|Version|Versione|Versão
Pièces|Parts|Piezas|Teile|Pezzi|Peças
Rayon|Category|Categoría|Kategorie|Categoria|Categoria
Numéro dans le clip|Number in the clip|Número en el clip|Nummer im Clip|Numero nella clip|Número no clipe
Dans le clip|In the clip|En el clip|Im Clip|Nella clip|No clipe
État|State|Estado|Zustand|Stato|Estado
Pneus crevés|Flat tyres|Neumáticos pinchados|Platte Reifen|Gomme bucate|Pneus furados
Portières arrachées|Doors torn off|Puertas arrancadas|Abgerissene Türen|Portiere strappate|Portas arrancadas
Saleté|Dirt|Suciedad|Schmutz|Sporco|Sujeira
Boue|Mud|Barro|Schlamm|Fango|Lama
Sirène|Siren|Sirena|Sirene|Sirena|Sirene
Peinture {0}|Paint {0}|Pintura {0}|Lack {0}|Vernice {0}|Pintura {0}
Ce véhicule n’a pas de peinture : ses couleurs font partie du modèle.|This vehicle has no paint: its colours are part of the model.|Este vehículo no tiene pintura: sus colores son parte del modelo.|Dieses Fahrzeug hat keinen Lack: Die Farben gehören zum Modell.|Questo veicolo non ha vernice: i colori fanno parte del modello.|Este veículo não tem pintura: as cores fazem parte do modelo.
Couleurs|Colours|Colores|Farben|Colori|Cores
Modifications|Modifications|Modificaciones|Modifikationen|Modifiche|Modificações
Aucune : il est tel qu’il sort de l’usine.|None: it’s just as it left the factory.|Ninguna: está tal como salió de fábrica.|Keine: Es ist wie ab Werk.|Nessuna: è come uscito di fabbrica.|Nenhuma: está como saiu de fábrica.
Le jeu ne donne un nom qu’aux jantes. Pour le reste, c’est le numéro de la pièce.|The game only names rims. For the rest, this is the part number.|El juego solo nombra las llantas. Lo demás es el número de pieza.|Das Spiel benennt nur Felgen. Sonst steht hier die Teilenummer.|Il gioco dà un nome solo ai cerchi. Per il resto, è il numero del pezzo.|O jogo só dá nome às rodas. Para o resto, é o número da peça.
Aide : {0}|Help: {0}|Ayuda: {0}|Hilfe: {0}|Aiuto: {0}|Ajuda: {0}
Ne plus choisir|Deselect|Deseleccionar|Auswahl aufheben|Deseleziona|Desmarcar
Clique pour le renommer|Click to rename|Haz clic para renombrar|Zum Umbenennen klicken|Clicca per rinominare|Clique para renomear
Réglages|Settings|Ajustes|Optionen|Impostazioni|Ajustes
Point précédent|Previous point|Punto anterior|Vorheriger Punkt|Punto precedente|Ponto anterior
Point {0} sur {1}|Point {0} of {1}|Punto {0} de {1}|Punkt {0} von {1}|Punto {0} di {1}|Ponto {0} de {1}
Un seul point|Only one point|Un solo punto|Nur ein Punkt|Un solo punto|Um só ponto
Point suivant|Next point|Punto siguiente|Nächster Punkt|Punto successivo|Próximo ponto
Retirer le point {0}|Remove point {0}|Quitar el punto {0}|Punkt {0} entfernen|Togli il punto {0}|Remover o ponto {0}
Projet|Project|Proyecto|Projekt|Progetto|Projeto
Repères|Markers|Marcadores|Marker|Marcatori|Marcadores
Clique sur un clip pour l’ajouter au film|Click a clip to add it to the film|Haz clic en un clip para añadirlo a la película|Klicke auf einen Clip, um ihn hinzuzufügen|Clicca una clip per aggiungerla al film|Clique em um clipe para adicioná-lo ao filme
Enregistrer un clip|Record a clip|Grabar un clip|Clip aufnehmen|Registra una clip|Gravar um clipe
Affichage des clips|Clip display|Vista de los clips|Clip-Ansicht|Vista delle clip|Exibição dos clipes
Vignettes|Thumbnails|Miniaturas|Miniaturen|Miniature|Miniaturas
Liste|List|Lista|Liste|Elenco|Lista
Aucun enregistrement pour l’instant. Ferme l’éditeur, ouvre le menu (F12, ou R1 + flèche gauche) et choisis Enregistrer : tout ce qui vit autour de toi est gardé, jusqu’à ce que tu l’arrêtes.|No recordings yet. Close the editor, open the menu (F12, or R1 + left arrow) and choose Record: everything alive around you is kept, until you stop it.|Aún no hay grabaciones. Cierra el editor, abre el menú (F12, o R1 + flecha izquierda) y elige Grabar: se guarda todo lo que ocurre a tu alrededor, hasta que lo detengas.|Noch keine Aufnahmen. Schließe den Editor, öffne das Menü (F12 oder R1 + Pfeil links) und wähle Aufnehmen: Alles um dich herum wird festgehalten, bis du stoppst.|Ancora nessuna registrazione. Chiudi l’editor, apri il menu (F12, o R1 + freccia sinistra) e scegli Registra: tutto ciò che vive intorno a te viene salvato, finché non la fermi.|Nenhuma gravação por enquanto. Feche o editor, abra o menu (F12, ou R1 + seta para a esquerda) e escolha Gravar: tudo o que vive ao seu redor é guardado, até você parar.
Des notes posées sur la table de montage|Notes placed on the timeline|Notas puestas en la línea de tiempo|Notizen auf der Zeitleiste|Note messe sulla timeline|Notas na linha do tempo
Poser un repère ici|Place a marker here|Poner un marcador aquí|Marker hier setzen|Metti un marcatore qui|Pôr um marcador aqui
Retirer ce repère|Remove this marker|Quitar este marcador|Diesen Marker entfernen|Togli questo marcatore|Remover este marcador
Aucun repère. Pose-en un pour retrouver un moment du film.|No markers. Place one to find a moment of the film again.|Ningún marcador. Pon uno para volver a encontrar un momento de la película.|Keine Marker. Setze einen, um eine Stelle im Film wiederzufinden.|Nessun marcatore. Mettine uno per ritrovare un momento del film.|Nenhum marcador. Ponha um para reencontrar um momento do filme.
Valables pour tous tes films|Apply to all your films|Valen para todas tus películas|Gelten für alle deine Filme|Valgono per tutti i tuoi film|Valem para todos os seus filmes
Repères sur l’image|Guides on the picture|Guías sobre la imagen|Hilfslinien im Bild|Guide sull’immagine|Guias na imagem
Règle des tiers|Rule of thirds|Regla de los tercios|Drittelregel|Regola dei terzi|Regra dos terços
Coordonnées de la caméra|Camera coordinates|Coordenadas de la cámara|Kamerakoordinaten|Coordinate della telecamera|Coordenadas da câmera
Affichées en bas de l’image, à côté de la vitesse : la position, l’orientation et l’instant du clip|Shown at the bottom of the picture, next to the speed: position, direction and clip time|Se muestran abajo en la imagen, junto a la velocidad: posición, orientación e instante del clip|Unten im Bild neben der Geschwindigkeit: Position, Ausrichtung und Zeitpunkt im Clip|Mostrate in basso nell’immagine, accanto alla velocità: posizione, orientamento e istante della clip|Mostradas embaixo na imagem, ao lado da velocidade: posição, orientação e instante do clipe
Zone sûre pour les titres|Title-safe area|Zona segura para títulos|Titelsicherer Bereich|Area sicura per i titoli|Área segura para títulos
Fermer le panneau|Close the panel|Cerrar el panel|Bereich schließen|Chiudi il pannello|Fechar o painel
janv.|Jan|ene|Jan.|gen|jan
févr.|Feb|feb|Feb.|feb|fev
mars|Mar|mar|März|mar|mar
avr.|Apr|abr|Apr.|apr|abr
mai|May|may|Mai|mag|mai
juin|Jun|jun|Juni|giu|jun
juil.|Jul|jul|Juli|lug|jul
août|Aug|ago|Aug.|ago|ago
sept.|Sep|sep|Sept.|set|set
oct.|Oct|oct|Okt.|ott|out
nov.|Nov|nov|Nov.|nov|nov
déc.|Dec|dic|Dez.|dic|dez
#0 {1} à #2 h #3|#0 {1}, #2:#3|#0 {1}, #2:#3|#0. {1}, #2:#3|#0 {1}, #2:#3|#0 {1}, #2:#3
Nom du clip|Clip name|Nombre del clip|Clipname|Nome della clip|Nome do clipe
Entrée pour garder, Échap pour annuler|Enter to keep, Esc to cancel|Intro para guardar, Esc para cancelar|Enter zum Behalten, Esc zum Abbrechen|Invio per tenere, Esc per annullare|Enter para manter, Esc para cancelar
{0}, #1 personnages, #2 véhicules|{0}, #1 characters, #2 vehicles|{0}, #1 personajes, #2 vehículos|{0}, #1 Figuren, #2 Fahrzeuge|{0}, #1 personaggi, #2 veicoli|{0}, #1 personagens, #2 veículos
{0} dans le jeu|{0} in game|{0} en el juego|{0} im Spiel|{0} nel gioco|{0} no jogo
Ajouter ce clip au film : {0}|Add this clip to the film: {0}|Añadir este clip a la película: {0}|Diesen Clip zum Film hinzufügen: {0}|Aggiungi questa clip al film: {0}|Adicionar este clipe ao filme: {0}
Ajouter ce clip au film|Add this clip to the film|Añadir este clip a la película|Diesen Clip zum Film hinzufügen|Aggiungi questa clip al film|Adicionar este clipe ao filme
Sa taille sur le disque|Its size on disk|Su tamaño en el disco|Seine Größe auf der Festplatte|La sua dimensione su disco|O tamanho dele no disco
Renommer ce clip|Rename this clip|Renombrar este clip|Diesen Clip umbenennen|Rinomina questa clip|Renomear este clipe
Supprimer ce clip|Delete this clip|Eliminar este clip|Diesen Clip löschen|Elimina questa clip|Excluir este clipe
Rien de choisi|Nothing selected|Nada elegido|Nichts ausgewählt|Niente di scelto|Nada escolhido
Clique sur un morceau de la table de montage, ou coche « Sélection » et clique dans l’image.|Click a piece on the timeline, or turn on “Select” and click in the picture.|Haz clic en un fragmento de la línea de tiempo, o activa «Selección» y haz clic en la imagen.|Klicke auf einen Abschnitt der Zeitleiste oder aktiviere „Auswahl“ und klicke ins Bild.|Clicca un pezzo della timeline, o attiva «Selezione» e clicca nell’immagine.|Clique em um trecho da linha do tempo, ou ative “Seleção” e clique na imagem.
Clip introuvable|Clip not found|Clip no encontrado|Clip nicht gefunden|Clip non trovata|Clipe não encontrado
Passage du clip|Part of the clip|Tramo del clip|Teil des Clips|Passaggio della clip|Trecho do clipe
Heure dans le jeu|In-game time|Hora del juego|Uhrzeit im Spiel|Ora nel gioco|Hora no jogo
figée|frozen|congelada|eingefroren|bloccata|congelada
changée|changed|cambiada|geändert|cambiata|alterada
{0}, figée|{0}, frozen|{0}, congelada|{0}, eingefroren|{0}, bloccata|{0}, congelada
{0}, changée|{0}, changed|{0}, cambiada|{0}, geändert|{0}, cambiata|{0}, alterada
#0 à #1 s|#0 to #1 s|#0 a #1 s|#0 bis #1 s|da #0 a #1 s|#0 a #1 s
#0 à #1|#0 to #1|#0 a #1|#0 bis #1|da #0 a #1|#0 a #1
Ce clip date d’avant l’enregistrement des gestes : les personnages glissent sans bouger. Refais-en un pour les avoir.|This clip predates gesture recording: characters glide without moving. Record a new one to get them.|Este clip es anterior a la grabación de gestos: los personajes se deslizan sin moverse. Graba otro para tenerlos.|Dieser Clip ist älter als die Bewegungsaufnahme: Figuren gleiten, ohne sich zu bewegen. Nimm einen neuen auf.|Questa clip è precedente alla registrazione dei gesti: i personaggi scivolano senza muoversi. Registrane una nuova per averli.|Este clipe é anterior à gravação de gestos: os personagens deslizam sem se mexer. Grave outro para tê-los.
Ce clip n’a pas de son : il date d’avant la version 1.4.|This clip has no sound: it predates version 1.4.|Este clip no tiene sonido: es anterior a la versión 1.4.|Dieser Clip hat keinen Ton: Er ist älter als Version 1.4.|Questa clip non ha audio: è precedente alla versione 1.4.|Este clipe não tem som: é anterior à versão 1.4.
Le fichier de ce clip n’est plus dans le dossier des prises.|This clip’s file is no longer in the recordings folder.|El archivo de este clip ya no está en la carpeta de grabaciones.|Die Datei dieses Clips ist nicht mehr im Aufnahmeordner.|Il file di questa clip non è più nella cartella delle registrazioni.|O arquivo deste clipe não está mais na pasta de gravações.
Glisse un point pour ralentir ou accélérer, et tire ses poignées blanches pour arrondir la courbe (Maj : une seule des deux). Double-clic pour ajouter un point, Suppr pour enlever celui qui est choisi.|Drag a point to slow down or speed up, and pull its white handles to round the curve (Shift: just one of the two). Double-click to add a point, Del to remove the selected one.|Arrastra un punto para ralentizar o acelerar, y tira de sus controles blancos para redondear la curva (Mayús: solo uno). Doble clic para añadir un punto, Supr para quitar el elegido.|Ziehe einen Punkt, um zu verlangsamen oder zu beschleunigen, und an den weißen Griffen, um die Kurve zu runden (Umschalt: nur einer). Doppelklick fügt einen Punkt hinzu, Entf entfernt den gewählten.|Trascina un punto per rallentare o accelerare, e tira le maniglie bianche per arrotondare la curva (Maiusc: solo una delle due). Doppio clic per aggiungere un punto, Canc per togliere quello scelto.|Arraste um ponto para desacelerar ou acelerar, e puxe as alças brancas para arredondar a curva (Shift: só uma delas). Duplo clique para adicionar um ponto, Del para remover o escolhido.
Retirer du film|Remove from the film|Quitar de la película|Aus dem Film entfernen|Togli dal film|Remover do filme
Avancer|Earlier|Adelantar|Früher|Anticipa|Adiantar
Reculer|Later|Retrasar|Später|Posticipa|Atrasar
Le passer avant le morceau d’avant|Move it before the previous piece|Pasarlo antes del fragmento anterior|Vor den vorherigen Abschnitt setzen|Spostalo prima del pezzo precedente|Passar para antes do trecho anterior
Le passer après le morceau suivant|Move it after the next piece|Pasarlo después del fragmento siguiente|Hinter den nächsten Abschnitt setzen|Spostalo dopo il pezzo successivo|Passar para depois do próximo trecho
En jeu|In game|En el juego|Im Spiel|In gioco|No jogo
Ouvrir ou fermer le menu|Open or close the menu|Abrir o cerrar el menú|Menü öffnen oder schließen|Apri o chiudi il menu|Abrir ou fechar o menu
Aller droit aux véhicules|Go straight to vehicles|Ir directo a los vehículos|Direkt zu den Fahrzeugen|Vai dritto ai veicoli|Ir direto aos veículos
Changer d’onglet dans le menu (Tab dans les réglages)|Change tab in the menu (Tab in the settings)|Cambiar de pestaña en el menú (Tab en los ajustes)|Reiter im Menü wechseln (Tab in den Einstellungen)|Cambia scheda nel menu (Tab nelle impostazioni)|Mudar de aba no menu (Tab nas configurações)
Page ↑ ↓|Page ↑ ↓|Página ↑ ↓|Bild ↑ ↓|Pag ↑ ↓|Page ↑ ↓
Dix lignes d’un coup|Ten lines at once|Diez líneas de golpe|Zehn Zeilen auf einmal|Dieci righe alla volta|Dez linhas de uma vez
Ouvrir ou fermer le menu, à la manette|Open or close the menu, on a controller|Abrir o cerrar el menú, con el mando|Menü öffnen oder schließen, mit dem Controller|Apri o chiudi il menu, col controller|Abrir ou fechar o menu, no controle
Changer d’onglet, à la manette|Change tab, on a controller|Cambiar de pestaña, con el mando|Reiter wechseln, mit dem Controller|Cambia scheda, col controller|Mudar de aba, no controle
Lancer ou arrêter la piste que tu ajoutes (R1 + → à la manette) ; maintenir : l’annuler ou la refaire|Start or stop the track you’re adding (R1 + → on a controller); hold: cancel or redo it|Iniciar o parar la pista que añades (R1 + → con el mando); mantener: cancelarla o repetirla|Zusatzspur starten oder stoppen (R1 + → am Controller); halten: verwerfen oder neu aufnehmen|Avvia o ferma la traccia che aggiungi (R1 + → col controller); tieni premuto: annullala o rifalla|Iniciar ou parar a faixa que você adiciona (R1 + → no controle); segurar: cancelar ou refazer
Performances de Tequila|Tequila performance|Rendimiento de Tequila|Tequila-Leistungsanzeige|Prestazioni di Tequila|Desempenho do Tequila
Réglages de Tequila|Tequila settings|Ajustes de Tequila|Tequila-Einstellungen|Impostazioni di Tequila|Configurações do Tequila
Lecture|Playback|Reproducción|Wiedergabe|Riproduzione|Reprodução
Espace|Space|Espacio|Leertaste|Spazio|Espaço
Lire ou mettre en pause|Play or pause|Reproducir o pausar|Abspielen oder pausieren|Riproduci o metti in pausa|Reproduzir ou pausar
Reculer ou avancer d’une image|Back or forward one frame|Atrás o adelante una imagen|Ein Bild zurück oder vor|Indietro o avanti di un fotogramma|Voltar ou avançar um quadro
Maj ← →|Shift ← →|Mayús ← →|Umschalt ← →|Maiusc ← →|Shift ← →
Une seconde|One second|Un segundo|Eine Sekunde|Un secondo|Um segundo
Début|Home|Inicio|Pos1|Inizio|Home
Aller au début|Go to the start|Ir al principio|Zum Anfang|Vai all’inizio|Ir para o início
Fin|End|Fin|Ende|Fine|End
Aller à la fin|Go to the end|Ir al final|Zum Ende|Vai alla fine|Ir para o fim
Montage|Editing|Montaje|Schnitt|Montaggio|Edição
Couper ce qui est choisi, à la tête de lecture|Cut the selection at the playhead|Cortar lo elegido en el cabezal|Auswahl am Abspielkopf schneiden|Taglia ciò che è scelto, alla testina|Cortar o que está escolhido, no cursor
Suppr|Del|Supr|Entf|Canc|Del
Retirer ce qui est choisi|Remove the selection|Quitar lo elegido|Auswahl entfernen|Togli ciò che è scelto|Remover o que está escolhido
Poser un repère|Place a marker|Poner un marcador|Marker setzen|Metti un marcatore|Pôr um marcador
Marque de rythme suivante (Maj B : précédente)|Next beat mark (Shift B: previous)|Marca de ritmo siguiente (Mayús B: anterior)|Nächste Taktmarke (Umschalt B: vorherige)|Segno di ritmo successivo (Maiusc B: precedente)|Próxima marca de ritmo (Shift B: anterior)
Poser ou retirer une marque de rythme|Place or remove a beat mark|Poner o quitar una marca de ritmo|Taktmarke setzen oder entfernen|Metti o togli un segno di ritmo|Pôr ou remover uma marca de ritmo
Ctrl Z|Ctrl Z|Ctrl Z|Strg Z|Ctrl Z|Ctrl Z
Ctrl Y|Ctrl Y|Ctrl Y|Strg Y|Ctrl Y|Ctrl Y
Ctrl|Ctrl|Ctrl|Strg|Ctrl|Ctrl
Rétablir|Redo|Rehacer|Wiederholen|Ripeti|Refazer
Ctrl molette|Ctrl wheel|Ctrl rueda|Strg Mausrad|Ctrl rotellina|Ctrl roda
Zoomer la table de montage|Zoom the timeline|Ampliar la línea de tiempo|Zeitleiste zoomen|Zooma la timeline|Zoom na linha do tempo
Faire défiler|Scroll|Desplazar|Scrollen|Scorri|Rolar
Échap|Esc|Esc|Esc|Esc|Esc
Fermer ce qui est ouvert|Close whatever is open|Cerrar lo que esté abierto|Offenes schließen|Chiudi ciò che è aperto|Fechar o que estiver aberto
Entrer, puis revenir au film|Enter, then go back to the film|Entrar y luego volver a la película|Öffnen, dann zurück zum Film|Entra, poi torna al film|Entrar e depois voltar ao filme
Regarder autour (clic droit depuis le film)|Look around (right-click from the film)|Mirar alrededor (clic derecho desde la película)|Umsehen (Rechtsklick aus dem Film)|Guarda intorno (clic destro dal film)|Olhar ao redor (clique direito a partir do filme)
Régler la vitesse|Set the speed|Ajustar la velocidad|Tempo einstellen|Regola la velocità|Ajustar a velocidade
Changer le champ de vision|Change the field of view|Cambiar el campo de visión|Sichtfeld ändern|Cambia il campo visivo|Mudar o campo de visão
Ajouter un point à ce qui est choisi|Add a point to the selection|Añadir un punto a lo elegido|Punkt zur Auswahl hinzufügen|Aggiungi un punto a ciò che è scelto|Adicionar um ponto ao que está escolhido
Placer dans l’image|Placing in the picture|Colocar en la imagen|Im Bild platzieren|Posizionare nell’immagine|Posicionar na imagem
Déplacer ce qui est choisi|Move the selection|Mover lo elegido|Auswahl verschieben|Sposta ciò che è scelto|Mover o que está escolhido
Le tourner|Rotate it|Girarlo|Drehen|Ruotalo|Girar
Changer sa taille (VFX)|Resize it (VFX)|Cambiar su tamaño (VFX)|Größe ändern (VFX)|Cambia la dimensione (VFX)|Mudar o tamanho (VFX)
Ses axes ou ceux du monde|Its axes or the world’s|Sus ejes o los del mundo|Eigene Achsen oder Weltachsen|I suoi assi o quelli del mondo|Eixos dele ou do mundo
En tirant : par pas réguliers|While dragging: in regular steps|Al arrastrar: a pasos regulares|Beim Ziehen: in gleichmäßigen Schritten|Trascinando: a passi regolari|Arrastando: em passos regulares
Sélection : choisir en cliquant dans l’image|Select: choose by clicking in the picture|Selección: elegir haciendo clic en la imagen|Auswahl: durch Klicken ins Bild wählen|Selezione: scegli cliccando nell’immagine|Seleção: escolher clicando na imagem
Clic|Click|Clic|Klick|Clic|Clique
Entourer dans l’image|Outline in the picture|Contornear en la imagen|Im Bild umranden|Contorna nell’immagine|Contornar na imagem
Passer au voisin de la liste|Go to the next one in the list|Pasar al siguiente de la lista|Zum nächsten in der Liste|Passa al vicino nell’elenco|Passar ao vizinho da lista
Ne plus entourer|Remove the outline|Quitar el contorno|Umrandung aufheben|Togli il contorno|Tirar o contorno
Piste {0}|Track {0}|Pista {0}|Spur {0}|Traccia {0}|Faixa {0}
Ce clip est trop ancien pour recevoir une piste.|This clip is too old to receive a track.|Este clip es demasiado antiguo para recibir una pista.|Dieser Clip ist zu alt für eine Zusatzspur.|Questa clip è troppo vecchia per ricevere una traccia.|Este clipe é antigo demais para receber uma faixa.
Arrête d’abord l’enregistrement en cours.|Stop the current recording first.|Detén primero la grabación en curso.|Stoppe zuerst die laufende Aufnahme.|Ferma prima la registrazione in corso.|Pare primeiro a gravação em andamento.
Pas plus de #0 pistes par clip.|No more than #0 tracks per clip.|No más de #0 pistas por clip.|Höchstens #0 Spuren pro Clip.|Non più di #0 tracce per clip.|No máximo #0 faixas por clipe.
Piste ajoutée. Appuie sur Espace pour la voir avec le clip.|Track added. Press Space to see it with the clip.|Pista añadida. Pulsa Espacio para verla con el clip.|Spur hinzugefügt. Drücke die Leertaste, um sie mit dem Clip zu sehen.|Traccia aggiunta. Premi Spazio per vederla con la clip.|Faixa adicionada. Aperte Espaço para vê-la com o clipe.
Trop court : rien n’a été ajouté.|Too short: nothing was added.|Demasiado corto: no se ha añadido nada.|Zu kurz: Es wurde nichts hinzugefügt.|Troppo corto: non è stato aggiunto nulla.|Curto demais: nada foi adicionado.
{0} retirée du film.|{0} removed from the film.|{0} quitada de la película.|{0} aus dem Film entfernt.|{0} tolta dal film.|{0} removida do filme.
{0} retirée du film. {1}|{0} removed from the film. {1}|{0} quitada de la película. {1}|{0} aus dem Film entfernt. {1}|{0} tolta dal film. {1}|{0} removida do filme. {1}
Elle reste dans les pistes du clip.|It stays among the clip’s tracks.|Sigue en las pistas del clip.|Sie bleibt bei den Spuren des Clips.|Resta tra le tracce della clip.|Ela continua nas faixas do clipe.
Piste remise dans le film.|Track put back in the film.|Pista devuelta a la película.|Spur wieder im Film.|Traccia rimessa nel film.|Faixa recolocada no filme.
Place la tête de lecture sur {0}.|Put the playhead on {0}.|Pon el cabezal sobre {0}.|Setze den Abspielkopf auf {0}.|Metti la testina su {0}.|Coloque o cursor sobre {0}.
Montrer cette piste|Show this track|Mostrar esta pista|Diese Spur zeigen|Mostra questa traccia|Mostrar esta faixa
Cacher cette piste|Hide this track|Ocultar esta pista|Diese Spur ausblenden|Nascondi questa traccia|Ocultar esta faixa
Montrer|Show|Mostrar|Zeigen|Mostra|Mostrar
Cacher|Hide|Ocultar|Ausblenden|Nascondi|Ocultar
{0} : glisse pour la décaler, tire un bord pour la raccourcir|{0}: drag to shift it, pull an edge to shorten it|{0}: arrástrala para desplazarla, tira de un borde para acortarla|{0}: ziehen zum Verschieben, am Rand ziehen zum Kürzen|{0}: trascina per spostarla, tira un bordo per accorciarla|{0}: arraste para deslocá-la, puxe uma borda para encurtá-la
Le clip se rejoue autour de toi depuis la tête de lecture, et tu joues dedans. Toi et ton véhicule êtes gardés sur une nouvelle piste ; le clip ne change pas. Tu te prépares, tu lances, puis un décompte de 3 secondes part. On passe au travers de ce qui est rejoué.|The clip replays around you from the playhead, and you act in it. You and your vehicle are kept on a new track; the clip doesn’t change. You get ready, you start, then a 3-second countdown runs. You pass through whatever is being replayed.|El clip se repite a tu alrededor desde el cabezal y tú actúas en él. Tú y tu vehículo quedáis en una pista nueva; el clip no cambia. Te preparas, lo lanzas y empieza una cuenta atrás de 3 segundos. Atraviesas lo que se reproduce.|Der Clip läuft ab dem Abspielkopf um dich herum, und du spielst mit. Du und dein Fahrzeug landen auf einer neuen Spur, der Clip bleibt unverändert. Du bereitest dich vor, startest, dann läuft ein 3-Sekunden-Countdown. Durch das Abgespielte gehst du hindurch.|La clip si ripete intorno a te dalla testina, e tu ci reciti dentro. Tu e il tuo veicolo finite su una nuova traccia; la clip non cambia. Ti prepari, avvii, poi parte un conto alla rovescia di 3 secondi. Si passa attraverso ciò che viene riprodotto.|O clipe se repete ao seu redor a partir do cursor, e você atua dentro dele. Você e seu veículo ficam em uma nova faixa; o clipe não muda. Você se prepara, inicia, e uma contagem de 3 segundos começa. Você atravessa o que está sendo reproduzido.
Ajouter une piste|Add a track|Añadir una pista|Spur hinzufügen|Aggiungi una traccia|Adicionar uma faixa
Gardées, hors du film :|Kept, outside the film:|Guardadas, fuera de la película:|Behalten, nicht im Film:|Conservate, fuori dal film:|Guardadas, fora do filme:
Remettre dans le film|Put back in the film|Devolver a la película|Zurück in den Film|Rimetti nel film|Recolocar no filme
Supprimer cette piste|Delete this track|Eliminar esta pista|Diese Spur löschen|Elimina questa traccia|Excluir esta faixa
Départ dans le clip|Start in the clip|Inicio en el clip|Start im Clip|Inizio nella clip|Início no clipe
Une image plus tôt|One frame earlier|Una imagen antes|Ein Bild früher|Un fotogramma prima|Um quadro antes
Une image plus tard|One frame later|Una imagen después|Ein Bild später|Un fotogramma dopo|Um quadro depois
Rejouer cette piste depuis le même instant|Perform this track again from the same moment|Volver a grabar esta pista desde el mismo instante|Diese Spur ab demselben Moment neu aufnehmen|Rigira questa traccia dallo stesso istante|Regravar esta faixa a partir do mesmo instante
Refaire|Redo|Repetir|Neu aufnehmen|Rifai|Refazer
Piste de {0}|Track of {0}|Pista de {0}|Spur von {0}|Traccia di {0}|Faixa de {0}
Piste ajoutée|Added track|Pista añadida|Zusatzspur|Traccia aggiunta|Faixa adicionada
Le fichier de cette piste n’est plus dans le dossier des prises.|This track’s file is no longer in the recordings folder.|El archivo de esta pista ya no está en la carpeta de grabaciones.|Die Datei dieser Spur ist nicht mehr im Aufnahmeordner.|Il file di questa traccia non è più nella cartella delle registrazioni.|O arquivo desta faixa não está mais na pasta de gravações.
Glisse la piste sur la table de montage pour la décaler, ou une image à la fois ici.|Drag the track on the timeline to shift it, or one frame at a time here.|Arrastra la pista en la línea de tiempo para desplazarla, o imagen a imagen aquí.|Ziehe die Spur auf der Zeitleiste, um sie zu verschieben, oder hier Bild für Bild.|Trascina la traccia sulla timeline per spostarla, o un fotogramma alla volta qui.|Arraste a faixa na linha do tempo para deslocá-la, ou um quadro por vez aqui.
Enlever ce qui vient avant la tête de lecture|Remove what comes before the playhead|Quitar lo que hay antes del cabezal|Alles vor dem Abspielkopf entfernen|Togli ciò che viene prima della testina|Remover o que vem antes do cursor
Commencer ici|Start here|Empezar aquí|Hier beginnen|Inizia qui|Começar aqui
Enlever ce qui vient après la tête de lecture|Remove what comes after the playhead|Quitar lo que hay después del cabezal|Alles nach dem Abspielkopf entfernen|Togli ciò che viene dopo la testina|Remover o que vem depois do cursor
Finir ici|End here|Terminar aquí|Hier enden|Finisci qui|Terminar aqui
Ce que tu enlèves n’est pas effacé : tire un bord de la piste sur la table de montage pour le retrouver. C la coupe en deux à la tête de lecture.|What you remove isn’t erased: pull an edge of the track on the timeline to get it back. C cuts it in two at the playhead.|Lo que quitas no se borra: tira de un borde de la pista en la línea de tiempo para recuperarlo. C la corta en dos en el cabezal.|Was du entfernst, wird nicht gelöscht: Ziehe am Rand der Spur auf der Zeitleiste, um es zurückzuholen. C teilt sie am Abspielkopf.|Ciò che togli non viene cancellato: tira un bordo della traccia sulla timeline per riaverlo. C la taglia in due alla testina.|O que você remove não é apagado: puxe uma borda da faixa na linha do tempo para recuperar. C a corta em duas no cursor.
sur {0}|on {0}|en {0}|auf {0}|su {0}|em {0}
Conduire le même|Drive the same one|Conducir el mismo|Das Gleiche fahren|Guida lo stesso|Dirigir o mesmo
Ajouter une piste avec|Add a track with it|Añadir una pista con él|Spur damit hinzufügen|Aggiungi una traccia con|Adicionar uma faixa com ele
Un véhicule identique t’attend au départ. Le tien reste où il est.|An identical vehicle waits for you at the start. Yours stays where it is.|Un vehículo idéntico te espera en la salida. El tuyo se queda donde está.|Ein identisches Fahrzeug wartet am Start auf dich. Deins bleibt, wo es ist.|Un veicolo identico ti aspetta alla partenza. Il tuo resta dov’è.|Um veículo idêntico espera por você na largada. O seu fica onde está.
La langue de ViceCut.|ViceCut’s language.|El idioma de ViceCut.|Die Sprache von ViceCut.|La lingua di ViceCut.|O idioma do ViceCut.
Importer|Import|Importar|Importieren|Importa|Importar
#0 s à #1 s|#0 s to #1 s|#0 s a #1 s|#0 s bis #1 s|da #0 s a #1 s|#0 s a #1 s
Projet supprimé.|Project deleted.|Proyecto eliminado.|Projekt gelöscht.|Progetto eliminato.|Projeto excluído.
Le projet n’a pas pu être écrit sur le disque. ViceCut le garde et réessaiera au prochain changement.|The project couldn’t be written to disk. ViceCut is keeping it and will try again at the next change.|No se ha podido escribir el proyecto en el disco. ViceCut lo conserva y lo intentará de nuevo con el próximo cambio.|Das Projekt konnte nicht gespeichert werden. ViceCut behält es und versucht es bei der nächsten Änderung erneut.|Impossibile scrivere il progetto sul disco. ViceCut lo conserva e riproverà alla prossima modifica.|Não foi possível gravar o projeto no disco. O ViceCut o mantém e tentará de novo na próxima alteração.
« {0} » est ouvert.|“{0}” is open.|«{0}» está abierto.|„{0}“ ist geöffnet.|«{0}» è aperto.|“{0}” está aberto.
Film sans titre (copie)|Untitled film (copy)|Película sin título (copia)|Film ohne Titel (Kopie)|Film senza titolo (copia)|Filme sem título (cópia)
Copie créée : « {0} ».|Copy created: “{0}”.|Copia creada: «{0}».|Kopie erstellt: „{0}“.|Copia creata: «{0}».|Cópia criada: “{0}”.
Pas écrit sur le disque|Not written to disk|No escrito en el disco|Nicht gespeichert|Non scritto sul disco|Não gravado no disco
Gardé automatiquement|Saved automatically|Guardado automáticamente|Automatisch gespeichert|Salvato automaticamente|Salvo automaticamente
aujourd’hui à #0 h #1|today, #0:#1|hoy, #0:#1|heute, #0:#1|oggi, #0:#1|hoje, #0:#1
hier à #0 h #1|yesterday, #0:#1|ayer, #0:#1|gestern, #0:#1|ieri, #0:#1|ontem, #0:#1
#0 {1} #2 à #3 h #4|#0 {1} #2, #3:#4|#0 {1} #2, #3:#4|#0. {1} #2, #3:#4|#0 {1} #2, #3:#4|#0 {1} #2, #3:#4
#0 morceau|#0 piece|#0 fragmento|#0 Abschnitt|#0 pezzo|#0 trecho
#0 morceaux|#0 pieces|#0 fragmentos|#0 Abschnitte|#0 pezzi|#0 trechos
Ouvrir « {0} »|Open “{0}”|Abrir «{0}»|„{0}“ öffnen|Apri «{0}»|Abrir “{0}”
Ouvert|Open|Abierto|Geöffnet|Aperto|Aberto
#0 clip introuvable|#0 clip missing|#0 clip no encontrado|#0 Clip fehlt|#0 clip mancante|#0 clipe não encontrado
#0 clips introuvables|#0 clips missing|#0 clips no encontrados|#0 Clips fehlen|#0 clip mancanti|#0 clipes não encontrados
Modifié {0}|Edited {0}|Modificado: {0}|Geändert: {0}|Modificato: {0}|Modificado: {0}
Dupliquer ce projet|Duplicate this project|Duplicar este proyecto|Dieses Projekt duplizieren|Duplica questo progetto|Duplicar este projeto
Supprimer ce projet|Delete this project|Eliminar este proyecto|Dieses Projekt löschen|Elimina questo progetto|Excluir este projeto
Gardés à chaque changement|Saved at every change|Guardados con cada cambio|Bei jeder Änderung gespeichert|Salvati a ogni modifica|Salvos a cada alteração
Nom du projet ouvert|Name of the open project|Nombre del proyecto abierto|Name des geöffneten Projekts|Nome del progetto aperto|Nome do projeto aberto
Format de l’image|Picture format|Formato de imagen|Bildformat|Formato dell’immagine|Formato da imagem
Nouveau projet|New project|Nuevo proyecto|Neues Projekt|Nuovo progetto|Novo projeto
Format|Format|Formato|Format|Formato|Formato
21:9 et 32:9 : les formats ultrawide des moniteurs. 21:9 : 2560 × 1080, 3440 × 1440, 5120 × 2160 ; 32:9 : 3840 × 1080, 5120 × 1440, 7680 × 2160.|21:9 and 32:9: ultrawide monitor formats. 21:9: 2560 × 1080, 3440 × 1440, 5120 × 2160; 32:9: 3840 × 1080, 5120 × 1440, 7680 × 2160.|21:9 y 32:9: los formatos ultrawide de monitores. 21:9: 2560 × 1080, 3440 × 1440, 5120 × 2160; 32:9: 3840 × 1080, 5120 × 1440, 7680 × 2160.|21:9 und 32:9: Ultrawide-Monitorformate. 21:9: 2560 × 1080, 3440 × 1440, 5120 × 2160; 32:9: 3840 × 1080, 5120 × 1440, 7680 × 2160.|21:9 e 32:9: i formati ultrawide dei monitor. 21:9: 2560 × 1080, 3440 × 1440, 5120 × 2160; 32:9: 3840 × 1080, 5120 × 1440, 7680 × 2160.|21:9 e 32:9: os formatos ultrawide de monitores. 21:9: 2560 × 1080, 3440 × 1440, 5120 × 2160; 32:9: 3840 × 1080, 5120 × 1440, 7680 × 2160.
Le montage va dans la corbeille de Windows. Les clips enregistrés restent dans le panneau Clips.|The edit goes to the Windows recycle bin. Recorded clips stay in the Clips panel.|El montaje va a la papelera de Windows. Los clips grabados siguen en el panel Clips.|Der Schnitt landet im Windows-Papierkorb. Aufgenommene Clips bleiben im Bereich Clips.|Il montaggio va nel cestino di Windows. Le clip registrate restano nel pannello Clip.|A edição vai para a lixeira do Windows. Os clipes gravados continuam no painel Clipes.
Garder le projet|Keep the project|Conservar el proyecto|Projekt behalten|Tieni il progetto|Manter o projeto
Supprimer le projet|Delete the project|Eliminar el proyecto|Projekt löschen|Elimina il progetto|Excluir o projeto
{0} : le jeu ne l’a pas remis dans la scène|{0}: the game didn’t put it back in the scene|{0}: el juego no lo ha devuelto a la escena|{0}: nicht wieder in der Szene|{0}: il gioco non l’ha rimesso nella scena|{0}: o jogo não o recolocou na cena
{0} : pas là à cet instant|{0}: not there at this moment|{0}: no está en este instante|{0}: in diesem Moment nicht da|{0}: non presente in questo istante|{0}: não está neste instante
tenu par {0}|held by {0}|sujeto por {0}|gehalten von {0}|tenuto da {0}|segurado por {0}
dans {0}|in {0}|en {0}|in {0}|in {0}|em {0}
conduit {0}|driving {0}|conduce {0}|fährt {0}|guida {0}|dirige {0}
Y aller|Go there|Ir allí|Hingehen|Vai lì|Ir até lá
Pose un clip dans le film : tout ce qu’il contient s’affiche ici, rangé.|Place a clip in the film: everything in it shows up here, sorted.|Pon un clip en la película: todo su contenido aparece aquí, ordenado.|Füge einen Clip in den Film ein: Sein Inhalt erscheint hier, sortiert.|Metti una clip nel film: tutto ciò che contiene appare qui, ordinato.|Coloque um clipe no filme: tudo o que ele contém aparece aqui, organizado.
Le clip s’ouvre…|The clip is opening…|El clip se está abriendo…|Der Clip wird geöffnet…|La clip si sta aprendo…|O clipe está abrindo…
Ouvre le clip pour voir tout ce qu’il contient.|Open the clip to see everything in it.|Abre el clip para ver todo lo que contiene.|Öffne den Clip, um seinen Inhalt zu sehen.|Apri la clip per vedere tutto ciò che contiene.|Abra o clipe para ver tudo o que ele contém.
Ouvrir le clip|Open the clip|Abrir el clip|Clip öffnen|Apri la clip|Abrir o clipe
Rien ne correspond à « {0} ».|Nothing matches “{0}”.|Nada coincide con «{0}».|Nichts passt zu „{0}“.|Niente corrisponde a «{0}».|Nada corresponde a “{0}”.
Rien ne correspond à « {0} » à cet instant.|Nothing matches “{0}” at this moment.|Nada coincide con «{0}» en este instante.|In diesem Moment passt nichts zu „{0}“.|Niente corrisponde a «{0}» in questo istante.|Nada corresponde a “{0}” neste instante.
Tout afficher|Show all|Mostrar todo|Alles anzeigen|Mostra tutto|Mostrar tudo
à cet instant|at this moment|en este instante|in diesem Moment|in questo istante|neste instante
Rien à cet instant.|Nothing at this moment.|Nada en este instante.|In diesem Moment nichts.|Niente in questo istante.|Nada neste instante.
Au plus près de la caméra : #0 m|Closest to the camera: #0 m|Lo más cerca de la cámara: #0 m|Kleinster Abstand zur Kamera: #0 m|Più vicino alla camera: #0 m|Mais perto da câmera: #0 m
Présent de {0} à {1} dans le clip|Present from {0} to {1} in the clip|Presente de {0} a {1} en el clip|Im Clip von {0} bis {1} zu sehen|Presente da {0} a {1} nella clip|Presente de {0} a {1} no clipe
Personnages|Characters|Personajes|Figuren|Personaggi|Personagens
Animaux|Animals|Animales|Tiere|Animali|Animais
Objets|Objects|Objetos|Objekte|Oggetti|Objetos
#0 autres cachés par la recherche.|#0 others hidden by the search.|#0 más ocultos por la búsqueda.|#0 weitere durch die Suche ausgeblendet.|Altri #0 nascosti dalla ricerca.|Outros #0 ocultos pela busca.
#0 autre caché par la recherche.|#0 other hidden by the search.|#0 más oculto por la búsqueda.|#0 weiteres durch die Suche ausgeblendet.|Altro #0 nascosto dalla ricerca.|Outro #0 oculto pela busca.
Aimanter les bords|Snap to edges|Imantar los bordes|An Kanten einrasten|Aggancia ai bordi|Prender às bordas
Lire en boucle|Loop playback|Reproducir en bucle|In Schleife abspielen|Riproduci in loop|Reproduzir em loop
Voir plus de film|Zoom out|Ver más película|Verkleinern|Vedi più film|Ver mais do filme
Zoom de la table de montage|Timeline zoom|Zoom de la línea de tiempo|Zeitleisten-Zoom|Zoom della timeline|Zoom da linha do tempo
Voir de plus près|Zoom in|Ver de más cerca|Vergrößern|Vedi più da vicino|Ver mais de perto
Pistes|Tracks|Pistas|Spuren|Tracce|Faixas
Voir tout le film|See the whole film|Ver toda la película|Ganzen Film zeigen|Vedi tutto il film|Ver o filme inteiro
Tout voir|Fit all|Ver todo|Alles zeigen|Vedi tutto|Ver tudo
Glisse pour te déplacer, tire un bord pour zoomer, double-clic pour tout voir|Drag to move, pull an edge to zoom, double-click to fit all|Arrastra para moverte, tira de un borde para hacer zoom, doble clic para verlo todo|Ziehen zum Bewegen, am Rand ziehen zum Zoomen, Doppelklick zeigt alles|Trascina per spostarti, tira un bordo per zoomare, doppio clic per vedere tutto|Arraste para se mover, puxe uma borda para dar zoom, duplo clique para ver tudo
Couper ce qui est choisi, à la tête de lecture (C)|Cut the selection at the playhead (C)|Cortar lo elegido en el cabezal (C)|Auswahl am Abspielkopf schneiden (C)|Taglia ciò che è scelto, alla testina (C)|Cortar o que está escolhido, no cursor (C)
Retirer ce qui est choisi (Suppr)|Remove the selection (Del)|Quitar lo elegido (Supr)|Auswahl entfernen (Entf)|Togli ciò che è scelto (Canc)|Remover o que está escolhido (Del)
Coupe précédente|Previous cut|Corte anterior|Vorheriger Schnitt|Taglio precedente|Corte anterior
Poser un repère (M)|Place a marker (M)|Poner un marcador (M)|Marker setzen (M)|Metti un marcatore (M)|Pôr um marcador (M)
Coupe suivante|Next cut|Corte siguiente|Nächster Schnitt|Taglio successivo|Próximo corte
Reculer d’une image (←)|Back one frame (←)|Retroceder una imagen (←)|Ein Bild zurück (←)|Indietro di un fotogramma (←)|Voltar um quadro (←)
Avancer d’une image (→)|Forward one frame (→)|Avanzar una imagen (→)|Ein Bild vor (→)|Avanti di un fotogramma (→)|Avançar um quadro (→)
Ajouter une piste : rejouer ce clip et jouer dedans|Add a track: replay this clip and act in it|Añadir una pista: repetir este clip y actuar en él|Spur hinzufügen: Clip erneut abspielen und mitspielen|Aggiungi una traccia: ripeti questa clip e recitaci dentro|Adicionar uma faixa: repetir este clipe e atuar nele
vitesse variable|variable speed|velocidad variable|variables Tempo|velocità variabile|velocidade variável
Clique sur un de tes clips, à gauche, pour le poser ici et le lire.|Click one of your clips, on the left, to place it here and play it.|Haz clic en uno de tus clips, a la izquierda, para ponerlo aquí y reproducirlo.|Klicke links auf einen deiner Clips, um ihn hier einzufügen und abzuspielen.|Clicca una delle tue clip, a sinistra, per metterla qui e riprodurla.|Clique em um dos seus clipes, à esquerda, para colocá-lo aqui e reproduzi-lo.
Enregistre d’abord un clip en jeu : il apparaîtra à gauche, prêt à poser ici.|Record a clip in game first: it will appear on the left, ready to place here.|Graba primero un clip en el juego: aparecerá a la izquierda, listo para ponerlo aquí.|Nimm zuerst im Spiel einen Clip auf: Er erscheint links und lässt sich hier einfügen.|Registra prima una clip in gioco: apparirà a sinistra, pronta da mettere qui.|Grave primeiro um clipe no jogo: ele aparecerá à esquerda, pronto para colocar aqui.
Constante|Constant|Constante|Konstant|Costante|Constante
Ralenti au milieu|Slow in the middle|Lento en medio|Langsam in der Mitte|Lento al centro|Lento no meio
Départ lent|Slow start|Inicio lento|Langsamer Start|Partenza lenta|Início lento
Fin lente|Slow end|Final lento|Langsames Ende|Fine lenta|Fim lento
Impact|Impact|Impacto|Aufprall|Impatto|Impacto
Accéléré au milieu|Fast in the middle|Rápido en medio|Schnell in der Mitte|Veloce al centro|Rápido no meio
Par à-coups|In bursts|A tirones|Stoßweise|A scatti|Aos trancos
même vitesse des deux côtés|same speed on both sides|misma velocidad en ambos lados|gleiches Tempo auf beiden Seiten|stessa velocità da entrambi i lati|mesma velocidade dos dois lados
Vitesse du morceau|Piece speed|Velocidad del fragmento|Tempo des Abschnitts|Velocità del pezzo|Velocidade do trecho
Ralenti|Slow motion|Cámara lenta|Zeitlupe|Rallentato|Câmera lenta
Accéléré|Speeded up|Acelerado|Zeitraffer|Accelerato|Acelerado
Courbe de vitesse, du début à la fin du morceau|Speed curve, from start to end of the piece|Curva de velocidad, del inicio al final del fragmento|Tempokurve vom Anfang bis zum Ende des Abschnitts|Curva di velocità, dall’inizio alla fine del pezzo|Curva de velocidade, do início ao fim do trecho
Du point choisi au suivant. Tu peux coller ici les quatre nombres d’un cubic-bezier|From the selected point to the next. You can paste the four numbers of a cubic-bezier here|Del punto elegido al siguiente. Puedes pegar aquí los cuatro números de un cubic-bezier|Vom gewählten Punkt zum nächsten. Hier kannst du die vier Zahlen eines cubic-bezier einfügen|Dal punto scelto al successivo. Puoi incollare qui i quattro numeri di un cubic-bezier|Do ponto escolhido ao seguinte. Você pode colar aqui os quatro números de um cubic-bezier
Vitesse moyenne|Average speed|Velocidad media|Durchschnittstempo|Velocità media|Velocidade média
La tienne|Yours|La tuya|Deine|La tua|A sua
{0} au lieu de {1}|{0} instead of {1}|{0} en lugar de {1}|{0} statt {1}|{0} invece di {1}|{0} em vez de {1}
Le premier et le dernier point ne s’enlèvent pas : glisse-les.|The first and last points can’t be removed: drag them.|El primer y el último punto no se pueden quitar: arrástralos.|Der erste und der letzte Punkt lassen sich nicht entfernen: Ziehe sie.|Il primo e l’ultimo punto non si tolgono: trascinali.|O primeiro e o último ponto não podem ser removidos: arraste-os.
Maintenir|Hold|Mantener|Halten|Tieni premuto|Segurar
Lancer|Start|Iniciar|Starten|Avvia|Iniciar
Menu|Menu|Menú|Menü|Menu|Menu
Le clip se met en place|The clip is getting into place|El clip se está preparando|Der Clip wird vorbereitet|La clip si sta preparando|O clipe está se preparando
Prépare-toi|Get ready|Prepárate|Mach dich bereit|Preparati|Prepare-se
Où ranger les vidéos de ViceCut|Where to save ViceCut’s videos|Dónde guardar los vídeos de ViceCut|Speicherort für ViceCut-Videos|Dove salvare i video di ViceCut|Onde salvar os vídeos do ViceCut
Musiques et vidéos|Music and videos|Música y vídeos|Musik und Videos|Musica e video|Músicas e vídeos
Tous les fichiers|All files|Todos los archivos|Alle Dateien|Tutti i file|Todos os arquivos
Choisis une musique|Choose some music|Elige una música|Wähle Musik aus|Scegli una musica|Escolha uma música
Choisir ce dossier|Choose this folder|Elegir esta carpeta|Diesen Ordner wählen|Scegli questa cartella|Escolher esta pasta
Interface mise à jour.|Interface updated.|Interfaz actualizada.|Oberfläche aktualisiert.|Interfaccia aggiornata.|Interface atualizada.
Le nom du clip n’a pas pu être gardé.|The clip’s name couldn’t be saved.|No se ha podido guardar el nombre del clip.|Der Clipname konnte nicht gespeichert werden.|Impossibile salvare il nome della clip.|Não foi possível salvar o nome do clipe.
Clip mis à la corbeille.|Clip moved to the recycle bin.|Clip enviado a la papelera.|Clip in den Papierkorb gelegt.|Clip spostata nel cestino.|Clipe movido para a lixeira.
Le clip n’a pas pu être supprimé : ses fichiers sont utilisés.|The clip couldn’t be deleted: its files are in use.|No se ha podido eliminar el clip: sus archivos están en uso.|Der Clip konnte nicht gelöscht werden: Seine Dateien werden verwendet.|Impossibile eliminare la clip: i suoi file sono in uso.|Não foi possível excluir o clipe: os arquivos estão em uso.
Projet mis à la corbeille.|Project moved to the recycle bin.|Proyecto enviado a la papelera.|Projekt in den Papierkorb gelegt.|Progetto spostato nel cestino.|Projeto movido para a lixeira.
Le projet n’a pas pu être supprimé : son fichier est utilisé.|The project couldn’t be deleted: its file is in use.|No se ha podido eliminar el proyecto: su archivo está en uso.|Das Projekt konnte nicht gelöscht werden: Seine Datei wird verwendet.|Impossibile eliminare il progetto: il file è in uso.|Não foi possível excluir o projeto: o arquivo está em uso.
Windows met trop longtemps à le lire|Windows is taking too long to read it|Windows tarda demasiado en leerlo|Windows braucht zu lange zum Lesen|Windows impiega troppo a leggerlo|O Windows demora demais para lê-lo
Windows ne sait pas lire ce fichier|Windows can’t read this file|Windows no puede leer este archivo|Windows kann diese Datei nicht lesen|Windows non sa leggere questo file|O Windows não consegue ler este arquivo
Musique mise à la corbeille.|Music moved to the recycle bin.|Música enviada a la papelera.|Musik in den Papierkorb gelegt.|Musica spostata nel cestino.|Música movida para a lixeira.
La musique n’a pas pu être supprimée : son fichier est utilisé.|The music couldn’t be deleted: its file is in use.|No se ha podido eliminar la música: su archivo está en uso.|Die Musik konnte nicht gelöscht werden: Ihre Datei wird verwendet.|Impossibile eliminare la musica: il file è in uso.|Não foi possível excluir a música: o arquivo está em uso.
le dossier des vidéos ne laisse pas écrire ({0})|the video folder can’t be written to ({0})|la carpeta de vídeos no permite escribir ({0})|der Videoordner ist schreibgeschützt ({0})|la cartella dei video non permette di scrivere ({0})|a pasta de vídeos não permite gravar ({0})
Mod rechargé.|Mod reloaded.|Mod recargado.|Mod neu geladen.|Mod ricaricata.|Mod recarregado.
La nouvelle version ne se lance pas, l’ancienne est gardée.|The new version won’t start, the old one is kept.|La nueva versión no arranca, se conserva la anterior.|Die neue Version startet nicht, die alte bleibt.|La nuova versione non si avvia, resta la precedente.|A nova versão não inicia, a antiga foi mantida.
L’enregistrement a rencontré une erreur et s’est coupé.|The recording hit an error and stopped.|La grabación ha encontrado un error y se ha detenido.|Bei der Aufnahme trat ein Fehler auf, sie wurde beendet.|La registrazione ha incontrato un errore e si è interrotta.|A gravação encontrou um erro e parou.
L’enregistrement n’a pas pu commencer.|The recording couldn’t start.|No se ha podido iniciar la grabación.|Die Aufnahme konnte nicht starten.|Impossibile avviare la registrazione.|Não foi possível iniciar a gravação.
le DLSS 5 ne se met pas en route. Vérifie dans les réglages de Tequila qu’il est installé|DLSS 5 won’t start. Check in Tequila’s settings that it is installed|el DLSS 5 no arranca. Comprueba en los ajustes de Tequila que está instalado|DLSS 5 startet nicht. Prüfe in den Tequila-Einstellungen, ob es installiert ist|il DLSS 5 non parte. Controlla nelle impostazioni di Tequila che sia installato|o DLSS 5 não inicia. Verifique nas configurações do Tequila se ele está instalado
l’image du jeu a changé de taille ou de format pendant l’export|the game picture changed size or format during the export|la imagen del juego ha cambiado de tamaño o formato durante la exportación|das Spielbild hat beim Export Größe oder Format geändert|l’immagine del gioco ha cambiato dimensione o formato durante l’esportazione|a imagem do jogo mudou de tamanho ou formato durante a exportação
une autre caméra du jeu a pris l’image. Ferme le clip, rouvre-le, puis relance l’export|another game camera took over the picture. Close the clip, open it again, then restart the export|otra cámara del juego ha tomado la imagen. Cierra el clip, vuelve a abrirlo y reinicia la exportación|eine andere Kamera des Spiels hat das Bild übernommen. Schließe den Clip, öffne ihn wieder und starte den Export neu|un’altra telecamera del gioco ha preso l’immagine. Chiudi la clip, riaprila, poi rilancia l’esportazione|outra câmera do jogo assumiu a imagem. Feche o clipe, abra-o de novo e reinicie a exportação
le jeu affiche en HDR : coupe le HDR de Windows avant d’exporter|the game is displaying in HDR: turn off Windows HDR before exporting|el juego se muestra en HDR: desactiva el HDR de Windows antes de exportar|das Spiel läuft in HDR: Schalte Windows-HDR vor dem Export aus|il gioco è in HDR: disattiva l’HDR di Windows prima di esportare|o jogo está em HDR: desative o HDR do Windows antes de exportar
la carte graphique a refusé l’export ({0})|the graphics card refused the export ({0})|la tarjeta gráfica ha rechazado la exportación ({0})|die Grafikkarte hat den Export abgelehnt ({0})|la scheda grafica ha rifiutato l’esportazione ({0})|a placa de vídeo recusou a exportação ({0})
il ne reste pas assez de mémoire sur la carte graphique|there isn’t enough graphics card memory left|no queda suficiente memoria en la tarjeta gráfica|der Grafikspeicher reicht nicht mehr aus|non resta abbastanza memoria sulla scheda grafica|não resta memória suficiente na placa de vídeo
la vidéo ne s’écrit pas assez vite : le disque est peut-être occupé|the video isn’t being written fast enough: the disk may be busy|el vídeo no se escribe con suficiente rapidez: quizá el disco esté ocupado|das Video wird zu langsam geschrieben: Vielleicht ist das Laufwerk ausgelastet|il video non si scrive abbastanza in fretta: forse il disco è occupato|o vídeo não é gravado rápido o bastante: talvez o disco esteja ocupado
la vidéo n’a pas pu être écrite|the video couldn’t be written|no se ha podido escribir el vídeo|das Video konnte nicht geschrieben werden|impossibile scrivere il video|não foi possível gravar o vídeo
cette version du jeu ne laisse pas mener son temps|this version of the game doesn’t let its clock be controlled|esta versión del juego no permite controlar su tiempo|diese Spielversion lässt ihre Uhr nicht steuern|questa versione del gioco non lascia controllare il suo tempo|esta versão do jogo não permite controlar o tempo dela
le fichier de cette prise est introuvable ou abîmé|this recording’s file is missing or damaged|el archivo de esta grabación falta o está dañado|die Datei dieser Aufnahme fehlt oder ist beschädigt|il file di questa registrazione manca o è danneggiato|o arquivo desta gravação não existe ou está danificado
cette prise vient d’une version plus récente de ViceCut|this recording comes from a newer version of ViceCut|esta grabación es de una versión más reciente de ViceCut|diese Aufnahme stammt aus einer neueren ViceCut-Version|questa registrazione viene da una versione più recente di ViceCut|esta gravação é de uma versão mais nova do ViceCut
cette prise est vide|this recording is empty|esta grabación está vacía|diese Aufnahme ist leer|questa registrazione è vuota|esta gravação está vazia
ce clip est trop ancien pour recevoir une piste|this clip is too old to receive a track|este clip es demasiado antiguo para recibir una pista|dieser Clip ist zu alt für eine Zusatzspur|questa clip è troppo vecchia per ricevere una traccia|este clipe é antigo demais para receber uma faixa
la relecture a rencontré une erreur et s’est coupée|playback hit an error and stopped|la reproducción ha encontrado un error y se ha detenido|bei der Wiedergabe trat ein Fehler auf, sie wurde beendet|la riproduzione ha incontrato un errore e si è interrotta|a reprodução encontrou um erro e parou
la relecture est coupée : recharge le mod (menu F12) pour la remettre en marche|playback is off: reload the mod (F12 menu) to get it going again|la reproducción está desactivada: recarga el mod (menú F12) para reactivarla|die Wiedergabe ist aus: Lade den Mod neu (F12-Menü), um sie wieder zu starten|la riproduzione è disattivata: ricarica la mod (menu F12) per riavviarla|a reprodução está desligada: recarregue o mod (menu F12) para reativá-la
ViceHook n’est pas là : les véhicules ont besoin de lui|ViceHook is missing: vehicles need it|falta ViceHook: los vehículos lo necesitan|ViceHook fehlt: Die Fahrzeuge brauchen es|manca ViceHook: serve ai veicoli|falta o ViceHook: os veículos precisam dele
ViceHook n’est pas là : l’enregistrement a besoin de lui|ViceHook is missing: recording needs it|falta ViceHook: la grabación lo necesita|ViceHook fehlt: Die Aufnahme braucht es|manca ViceHook: serve alla registrazione|falta o ViceHook: a gravação precisa dele
ViceHook n’est pas là : la relecture a besoin de lui|ViceHook is missing: playback needs it|falta ViceHook: la reproducción lo necesita|ViceHook fehlt: Die Wiedergabe braucht es|manca ViceHook: serve alla riproduzione|falta o ViceHook: a reprodução precisa dele
le programme qui écrit la vidéo s’est arrêté|the program that writes the video stopped|el programa que escribe el vídeo se ha detenido|das Programm, das das Video schreibt, wurde beendet|il programma che scrive il video si è fermato|o programa que grava o vídeo parou
le programme qui écrit la vidéo ne se lance pas|the program that writes the video won’t start|el programa que escribe el vídeo no arranca|das Programm, das das Video schreibt, startet nicht|il programma che scrive il video non si avvia|o programa que grava o vídeo não inicia
l’aperçu n’a pas pu être écrit|the preview couldn’t be written|no se ha podido escribir la vista previa|die Vorschau konnte nicht geschrieben werden|impossibile scrivere l’anteprima|não foi possível gravar a prévia
le son n’a pas pu être écrit (disque plein ?)|the sound couldn’t be written (disk full?)|no se ha podido escribir el sonido (¿disco lleno?)|der Ton konnte nicht geschrieben werden (Laufwerk voll?)|impossibile scrivere l’audio (disco pieno?)|não foi possível gravar o som (disco cheio?)
ces réglages ne vont pas|these settings don’t work|estos ajustes no sirven|diese Einstellungen passen nicht|queste impostazioni non vanno bene|estas configurações não servem
une vidéo de ce nom existe déjà|a video with this name already exists|ya existe un vídeo con este nombre|ein Video mit diesem Namen gibt es schon|esiste già un video con questo nome|já existe um vídeo com este nome
le dossier de ViceCut ne laisse pas écrire|ViceCut’s folder can’t be written to|la carpeta de ViceCut no permite escribir|der ViceCut-Ordner ist schreibgeschützt|la cartella di ViceCut non permette di scrivere|a pasta do ViceCut não permite gravar
le fichier d’une musique du film a disparu|the file of one of the film’s music tracks is gone|ha desaparecido el archivo de una música de la película|die Datei einer Musik des Films ist verschwunden|il file di una musica del film è sparito|o arquivo de uma música do filme sumiu
les musiques du film ne se lisent pas|the film’s music can’t be read|no se puede leer la música de la película|die Musik des Films lässt sich nicht lesen|le musiche del film non si leggono|não é possível ler as músicas do filme
Pistolet|Pistol|Pistola|Pistole|Pistola|Pistola
Pistolet {0}|{0} pistol|Pistola {0}|Pistole {0}|Pistola {0}|Pistola {0}
Revolver {0}|{0} revolver|Revólver {0}|Revolver {0}|Revolver {0}|Revólver {0}
Mitraillette {0}|{0} SMG|Subfusil {0}|MP {0}|Mitra {0}|Submetralhadora {0}
Fusil à pompe|Shotgun|Escopeta|Schrotflinte|Fucile a pompa|Escopeta
Fusil à pompe {0}|{0} shotgun|Escopeta {0}|Schrotflinte {0}|Fucile a pompa {0}|Escopeta {0}
Fusil d’assaut|Assault rifle|Fusil de asalto|Sturmgewehr|Fucile d’assalto|Fuzil de assalto
Fusil d’assaut {0}|{0} assault rifle|Fusil de asalto {0}|Sturmgewehr {0}|Fucile d’assalto {0}|Fuzil de assalto {0}
Cocktail Molotov|Molotov cocktail|Cóctel molotov|Molotowcocktail|Molotov|Coquetel molotov
Bombe collante|Sticky bomb|Bomba lapa|Haftbombe|Bomba adesiva|Bomba adesiva
Batte en aluminium|Aluminium bat|Bate de aluminio|Aluminiumschläger|Mazza d’alluminio|Taco de alumínio
Batte de base-ball|Baseball bat|Bate de béisbol|Baseballschläger|Mazza da baseball|Taco de beisebol
Matraque|Baton|Porra|Schlagstock|Manganello|Cassetete
Poing américain|Brass knuckles|Puño americano|Schlagring|Tirapugni|Soco-inglês
Couteau de brousse|Bush knife|Cuchillo de monte|Buschmesser|Coltello da boscaglia|Faca de mato
Couteau de chef|Chef’s knife|Cuchillo de cocina|Kochmesser|Coltello da chef|Faca de chef
Marteau|Hammer|Martillo|Hammer|Martello|Martelo
Hachoir|Cleaver|Cuchilla|Hackbeil|Mannaia|Cutelo
Massette|Club hammer|Maza pequeña|Fäustel|Mazzetta|Marreta pequena
Couteau de combat|Combat knife|Cuchillo de combate|Kampfmesser|Coltello da combattimento|Faca de combate
Pied-de-biche|Crowbar|Palanca|Brecheisen|Piede di porco|Pé de cabra
Couteau de plongée|Diving knife|Cuchillo de buceo|Tauchermesser|Coltello da sub|Faca de mergulho
Couteau de poche|Pocket knife|Navaja|Taschenmesser|Coltellino|Canivete
Couteau à filet|Fillet knife|Cuchillo de filetear|Filetiermesser|Coltello da filetto|Faca de filetar
Couteau de chasse|Hunting knife|Cuchillo de caza|Jagdmesser|Coltello da caccia|Faca de caça
Machette|Machete|Machete|Machete|Machete|Facão
Maillet|Mallet|Mazo|Holzhammer|Mazzuolo|Macete
Tuyau|Pipe|Tubo|Rohr|Tubo|Cano
Clé à tube|Pipe wrench|Llave de tubo|Rohrzange|Giratubi|Chave de cano
Queue de billard|Pool cue|Taco de billar|Billardqueue|Stecca da biliardo|Taco de sinuca
Pelle|Shovel|Pala|Schaufel|Pala|Pá
Masse|Sledgehammer|Mazo grande|Vorschlaghammer|Mazza|Marreta
Bêche|Spade|Laya|Spaten|Vanga|Pá reta
Couteau de survie|Survival knife|Cuchillo de supervivencia|Überlebensmesser|Coltello da sopravvivenza|Faca de sobrevivência
Cran d’arrêt|Switchblade|Navaja automática|Springmesser|Coltello a scatto|Canivete automático
Clé dynamométrique|Torque wrench|Llave dinamométrica|Drehmomentschlüssel|Chiave dinamometrica|Torquímetro
Couteau à légumes|Vegetable knife|Cuchillo de verduras|Gemüsemesser|Coltello da verdure|Faca de legumes
Clé|Wrench|Llave|Schraubenschlüssel|Chiave|Chave
Jumelles|Binoculars|Prismáticos|Fernglas|Binocolo|Binóculo
Appareil photo|Camera|Cámara de fotos|Fotoapparat|Fotocamera|Câmera fotográfica
Lampe torche|Flashlight|Linterna|Taschenlampe|Torcia elettrica|Lanterna
Jerrican|Jerry can|Bidón|Kanister|Tanica|Galão
Détecteur de métaux|Metal detector|Detector de metales|Metalldetektor|Metal detector|Detector de metais
Ballon de basket|Basketball|Balón de baloncesto|Basketball|Pallone da basket|Bola de basquete
Canne à pêche|Fishing rod|Caña de pescar|Angel|Canna da pesca|Vara de pescar
Ballon de football américain|American football|Balón de fútbol americano|Football|Pallone da football|Bola de futebol americano
Petit ballon de football américain|Small American football|Balón pequeño de fútbol americano|Kleiner Football|Piccolo pallone da football|Bola pequena de futebol americano
Club de golf|Golf club|Palo de golf|Golfschläger|Mazza da golf|Taco de golfe
Raquette de tennis|Tennis racket|Raqueta de tenis|Tennisschläger|Racchetta da tennis|Raquete de tênis
Ballon de volley|Volleyball|Balón de voleibol|Volleyball|Pallone da pallavolo|Bola de vôlei
Disque volant|Flying disc|Disco volador|Wurfscheibe|Disco volante|Disco voador
Œuf de Pâques|Easter egg|Huevo de Pascua|Osterei|Uovo di Pasqua|Ovo de Páscoa
Oiseaux|Birds|Aves|Vögel|Uccelli|Aves
Poissons|Fish|Peces|Fische|Pesci|Peixes
Mammifères|Mammals|Mamíferos|Säugetiere|Mammiferi|Mamíferos
Reptiles|Reptiles|Reptiles|Reptilien|Rettili|Répteis
Grenouilles et crapauds|Frogs and toads|Ranas y sapos|Frösche und Kröten|Rane e rospi|Rãs e sapos
Crabes|Crabs|Cangrejos|Krabben|Granchi|Caranguejos
Insectes|Insects|Insectos|Insekten|Insetti|Insetos
Grenouille|Frog|Rana|Frosch|Rana|Rã
Crapaud|Toad|Sapo|Kröte|Rospo|Sapo
Anhinga|Anhinga|Anhinga|Schlangenhalsvogel|Aninga|Biguatinga
Caracara|Caracara|Caracara|Karakara|Caracara|Carcará
Cardinal|Cardinal|Cardenal|Kardinal|Cardinale|Cardeal
Mésange|Chickadee|Carbonero|Meise|Cincia|Chapim
Poule|Chicken|Gallina|Huhn|Gallina|Galinha
Cacatoès|Cockatoo|Cacatúa|Kakadu|Cacatua|Cacatua
Cormoran|Cormorant|Cormorán|Kormoran|Cormorano|Corvo-marinho
Grue|Crane|Grulla|Kranich|Gru|Grou
Corbeau|Crow|Cuervo|Krähe|Corvo|Corvo
Dodo|Dodo|Dodo|Dodo|Dodo|Dodô
Canard|Duck|Pato|Ente|Anatra|Pato
Aigle|Eagle|Águila|Adler|Aquila|Águia
Aigrette|Egret|Garceta|Silberreiher|Garzetta|Garça-branca
Faucon|Falcon|Halcón|Falke|Falco|Falcão
Pinson|Finch|Pinzón|Fink|Fringuello|Tentilhão
Flamant rose|Flamingo|Flamenco|Flamingo|Fenicottero|Flamingo
Frégate|Frigatebird|Fragata|Fregattvogel|Fregata|Fragata
Gallinule|Gallinule|Gallineta|Teichhuhn|Gallinella d’acqua|Frango-d’água
Fou de Bassan|Gannet|Alcatraz|Basstölpel|Sula|Atobá
Oie|Goose|Ganso|Gans|Oca|Ganso
Mouette|Gull|Gaviota|Möwe|Gabbiano|Gaivota
Buse|Hawk|Busardo|Bussard|Poiana|Gavião
Héron|Heron|Garza|Reiher|Airone|Garça
Ibis|Ibis|Ibis|Ibis|Ibis|Íbis
Geai|Jay|Arrendajo|Häher|Ghiandaia|Gaio
Pluvier|Killdeer|Chorlito|Regenpfeifer|Piviere|Batuíra
Plongeon|Loon|Colimbo|Seetaucher|Strolaga|Mobelha
Moqueur|Mockingbird|Sinsonte|Spottdrossel|Mimo|Sabiá-do-campo
Oriole|Oriole|Oropéndola|Pirol|Rigogolo|Corrupião
Balbuzard|Osprey|Águila pescadora|Fischadler|Falco pescatore|Águia-pescadora
Chouette|Owl|Búho|Eule|Gufo|Coruja
Perruche|Parakeet|Periquito|Sittich|Parrocchetto|Periquito
Perroquet|Parrot|Loro|Papagei|Pappagallo|Papagaio
Paon|Peafowl|Pavo real|Pfau|Pavone|Pavão
Pélican|Pelican|Pelícano|Pelikan|Pellicano|Pelicano
Pigeon|Pigeon|Paloma|Taube|Piccione|Pombo
Merle|Robin|Mirlo|Wanderdrossel|Merlo|Tordo
Bécasseau|Sanderling|Correlimos|Sanderling|Piovanello|Maçarico-branco
Chevalier|Sandpiper|Andarríos|Uferläufer|Piro piro|Maçarico
Moineau|Sparrow|Gorrión|Spatz|Passero|Pardal
Spatule|Spoonbill|Espátula|Löffler|Spatola|Colhereiro
Cigogne|Stork|Cigüeña|Storch|Cicogna|Cegonha
Cygne|Swan|Cisne|Schwan|Cigno|Cisne
Sterne|Tern|Charrán|Seeschwalbe|Sterna|Trinta-réis
Dindon|Turkey|Pavo|Truthahn|Tacchino|Peru
Vautour|Vulture|Buitre|Geier|Avvoltoio|Urubu
Pic|Woodpecker|Pájaro carpintero|Specht|Picchio|Pica-pau
Crabe|Crab|Cangrejo|Krabbe|Granchio|Caranguejo
Barracuda|Barracuda|Barracuda|Barrakuda|Barracuda|Barracuda
Bar|Bass|Lubina|Barsch|Branzino|Robalo
Crapet|Bluegill|Pez sol de agua dulce|Sonnenbarsch|Persico sole|Perca-sol
Carpe|Carp|Carpa|Karpfen|Carpa|Carpa
Poisson-chat|Catfish|Bagre|Wels|Pesce gatto|Bagre
Meunier|Chubsucker|Matalote|Saugkarpfen|Catostomo|Sugador
Cobia|Cobia|Cobia|Cobia|Cobia|Bijupirá
Demoiselle|Damselfish|Damisela|Riffbarsch|Pesce damigella|Peixe-donzela
Dorade coryphène|Mahi-mahi|Dorado|Goldmakrele|Lampuga|Dourado-do-mar
Tambour|Drum|Corvina|Trommelfisch|Ombrina|Corvina
Anguille|Eel|Anguila|Aal|Anguilla|Enguia
Poisson|Fish|Pez|Fisch|Pesce|Peixe
Poisson mutant|Mutant fish|Pez mutante|Mutantenfisch|Pesce mutante|Peixe mutante
Lépisosté|Gar|Pejelagarto|Knochenhecht|Luccio alligatore|Peixe-lagarto
Mérou|Grouper|Mero|Zackenbarsch|Cernia|Garoupa
Gorette|Grunt|Roncador|Grunzer|Pesce grugnitore|Cocoroca
Hareng|Herring|Arenque|Hering|Aringa|Arenque
Labre|Hogfish|Pez perro|Eberfisch|Pesce porco|Bodião
Carangue|Jack|Jurel|Stachelmakrele|Carango|Xaréu
Méduse|Jellyfish|Medusa|Qualle|Medusa|Água-viva
Poisson-lion|Lionfish|Pez león|Feuerfisch|Pesce leone|Peixe-leão
Maquereau|Mackerel|Caballa|Makrele|Sgombro|Cavala
Poisson-perroquet|Parrotfish|Pez loro|Papageifisch|Pesce pappagallo|Peixe-papagaio
Permit|Permit|Palometa|Permit|Permit|Pampo
Brochet|Pickerel|Lucio|Hecht|Luccio|Lúcio
Daurade|Porgy|Pargo|Brasse|Orata|Pargo
Raie|Ray|Raya|Rochen|Razza|Raia
Voilier|Sailfish|Pez vela|Fächerfisch|Pesce vela|Agulhão-vela
Requin|Shark|Tiburón|Hai|Squalo|Tubarão
Vivaneau|Snapper|Huachinango|Schnapper|Lutiano|Vermelho-caranha
Snook|Snook|Róbalo|Snook|Snook|Robalo-flecha
Chèvre de mer|Spadefish|Chabela|Spatenfisch|Pesce vanga|Enxada
Pastenague|Stingray|Pastinaca|Stechrochen|Trigone|Arraia
Poisson-lune|Sunfish|Pez luna|Mondfisch|Pesce luna|Peixe-lua
Espadon|Swordfish|Pez espada|Schwertfisch|Pesce spada|Peixe-espada
Tarpon|Tarpon|Sábalo|Tarpun|Tarpone|Tarpão
Thon|Tuna|Atún|Thunfisch|Tonno|Atum
Mouche|Fly|Mosca|Fliege|Mosca|Mosca
Tatou|Armadillo|Armadillo|Gürteltier|Armadillo|Tatu
Chauve-souris|Bat|Murciélago|Fledermaus|Pipistrello|Morcego
Ours|Bear|Oso|Bär|Orso|Urso
Sanglier|Boar|Jabalí|Wildschwein|Cinghiale|Javali
Lynx|Bobcat|Lince|Rotluchs|Lince|Lince
Chat|Cat|Gato|Katze|Gatto|Gato
Vache|Cow|Vaca|Kuh|Mucca|Vaca
Chimpanzé|Chimpanzee|Chimpancé|Schimpanse|Scimpanzé|Chimpanzé
Coyote|Coyote|Coyote|Kojote|Coyote|Coiote
Cerf|Deer|Ciervo|Hirsch|Cervo|Cervo
Chien|Dog|Perro|Hund|Cane|Cachorro
Dauphin|Dolphin|Delfín|Delfin|Delfino|Golfinho
Renard|Fox|Zorro|Fuchs|Volpe|Raposa
Chèvre|Goat|Cabra|Ziege|Capra|Cabra
Cheval|Horse|Caballo|Pferd|Cavallo|Cavalo
Macaque|Macaque|Macaco|Makake|Macaco|Macaco-rhesus
Lamantin|Manatee|Manatí|Seekuh|Lamantino|Peixe-boi
Singe|Monkey|Mono|Affe|Scimmia|Macaco
Souris|Mouse|Ratón|Maus|Topo|Camundongo
Rat musqué|Muskrat|Rata almizclera|Bisamratte|Topo muschiato|Rato-almiscarado
Ragondin|Nutria|Coipú|Nutria|Nutria|Ratão-do-banhado
Opossum|Opossum|Zarigüeya|Opossum|Opossum|Gambá
Loutre|Otter|Nutria|Otter|Lontra|Lontra
Panthère|Panther|Pantera|Panther|Pantera|Pantera
Cochon|Pig|Cerdo|Schwein|Maiale|Porco
Lapin|Rabbit|Conejo|Kaninchen|Coniglio|Coelho
Raton laveur|Raccoon|Mapache|Waschbär|Procione|Guaxinim
Rat|Rat|Rata|Ratte|Ratto|Rato
Mouton|Sheep|Oveja|Schaf|Pecora|Ovelha
Mouffette|Skunk|Mofeta|Stinktier|Moffetta|Cangambá
Écureuil|Squirrel|Ardilla|Eichhörnchen|Scoiattolo|Esquilo
Tigre|Tiger|Tigre|Tiger|Tigre|Tigre
Baleine|Whale|Ballena|Wal|Balena|Baleia
Alligator|Alligator|Caimán americano|Alligator|Alligatore|Jacaré
Caïman|Caiman|Caimán|Kaiman|Caimano|Caimão
Crocodile|Crocodile|Cocodrilo|Krokodil|Coccodrillo|Crocodilo
Iguane|Iguana|Iguana|Leguan|Iguana|Iguana
Varan|Monitor lizard|Varano|Waran|Varano|Varano
Serpent|Snake|Serpiente|Schlange|Serpente|Cobra
Tortue terrestre|Tortoise|Tortuga terrestre|Landschildkröte|Testuggine|Jabuti
Tortue|Turtle|Tortuga|Schildkröte|Tartaruga|Tartaruga
nudiste|nudist|nudista|FKK|nudista|nudista
en maillot|in swimwear|en bañador|in Badekleidung|in costume|de roupa de banho
à la plage|at the beach|en la playa|am Strand|in spiaggia|na praia
à l’hôpital|in hospital|en el hospital|im Krankenhaus|in ospedale|no hospital
à la rue|homeless|sin techo|obdachlos|senzatetto|em situação de rua
police|police|policía|Polizei|polizia|polícia
garde-côte|coastguard|guardacostas|Küstenwache|guardia costiera|guarda costeira
garde-côtes|coastguard|guardacostas|Küstenwache|guardia costiera|guarda costeira
armée|army|ejército|Militär|esercito|exército
pompier|firefighter|bombero|Feuerwehr|vigile del fuoco|bombeiro
pompiers|fire department|bomberos|Feuerwehr|vigili del fuoco|bombeiros
soins|medical|sanitario|Medizin|sanitario|saúde
sauvetage|lifeguard|socorrista|Rettungsschwimmer|bagnino|salva-vidas
sécurité|security|seguridad|Sicherheit|sicurezza|segurança
aviation|aviation|aviación|Luftfahrt|aviazione|aviação
bateaux|boats|barcos|Boote|barche|barcos
au volant|driver|conductor|am Steuer|alla guida|ao volante
garage|garage|taller|Werkstatt|officina|oficina
au travail|at work|trabajando|bei der Arbeit|al lavoro|trabalhando
à la ferme|farm|en la granja|auf der Farm|in fattoria|na fazenda
restauration|food service|hostelería|Gastronomie|ristorazione|restaurante
au club|at the club|en la discoteca|im Club|al club|na balada
à l’hôtel|hotel|en el hotel|im Hotel|in hotel|no hotel
au magasin|shop|en la tienda|im Laden|in negozio|na loja
sport|sport|deporte|Sport|sport|esporte
à la pêche|fishing|pescando|beim Angeln|a pesca|pescando
à la chasse|hunting|cazando|auf der Jagd|a caccia|caçando
en affaires|business|de negocios|Business|in affari|de negócios
louche|shady|sospechoso|zwielichtig|losco|suspeito
touriste|tourist|turista|Tourist|turista|turista
look à part|alternative look|estilo alternativo|alternativer Look|look particolare|visual alternativo
chic|chic|elegante|schick|elegante|chique
de la campagne|country|de campo|vom Land|di campagna|do interior
à la retraite|retired|jubilado|im Ruhestand|in pensione|aposentado
Personnages de l’histoire|Story characters|Personajes de la historia|Figuren der Story|Personaggi della storia|Personagens da história
Mannequin|Mannequin|Maniquí|Schaufensterpuppe|Manichino|Manequim
Autres personnages|Other characters|Otros personajes|Andere Figuren|Altri personaggi|Outros personagens
Jeune femme|Young woman|Mujer joven|Junge Frau|Ragazza|Mulher jovem
Jeune homme|Young man|Hombre joven|Junger Mann|Ragazzo|Homem jovem
Femme âgée|Elderly woman|Mujer mayor|Ältere Frau|Donna anziana|Idosa
Homme âgé|Elderly man|Hombre mayor|Älterer Mann|Uomo anziano|Idoso
Femme|Woman|Mujer|Frau|Donna|Mulher
Homme|Man|Hombre|Mann|Uomo|Homem
membre d’une bande|gang member|pandillero|Gangmitglied|membro di una banda|membro de gangue
Passants|Pedestrians|Transeúntes|Passanten|Passanti|Pedestres
Au travail|At work|Trabajando|Bei der Arbeit|Al lavoro|Trabalhando
Bandes|Gangs|Bandas|Gangs|Bande|Gangues
Vélos et trottinettes|Bikes and scooters|Bicis y patinetes|Fahrräder und Roller|Bici e monopattini|Bicicletas e patinetes
Bateaux|Boats|Barcos|Boote|Barche|Barcos
Bus|Buses|Autobuses|Busse|Autobus|Ônibus
Voitures|Cars|Coches|Autos|Auto|Carros
Motos|Motorbikes|Motos|Motorräder|Moto|Motos
Quads et buggys|Quads and buggies|Quads y buggies|Quads und Buggys|Quad e buggy|Quadriciclos e buggies
Avions et hélicoptères|Planes and helicopters|Aviones y helicópteros|Flugzeuge und Hubschrauber|Aerei ed elicotteri|Aviões e helicópteros
Remorques|Trailers|Remolques|Anhänger|Rimorchi|Reboques
Trains|Trains|Trenes|Züge|Treni|Trens
Camions|Trucks|Camiones|Lastwagen|Camion|Caminhões
Camionnettes|Vans|Furgonetas|Transporter|Furgoni|Vans
Police|Police|Policía|Polizei|Polizia|Polícia
Secours|Emergency services|Emergencias|Rettungsdienste|Soccorso|Resgate
Armée|Military|Ejército|Militär|Esercito|Exército
Engins et utilitaires|Utility and industrial|Maquinaria y servicios|Nutz- und Baufahrzeuge|Mezzi da lavoro|Máquinas e utilitários
ancienne|classic|clásico|Oldtimer|d’epoca|clássico
citadine|compact|compacto|Kleinwagen|citycar|compacto
cabriolet|convertible|descapotable|Cabrio|cabriolet|conversível
coupé|coupé|cupé|Coupé|coupé|cupê
préparée|custom|personalizado|getunt|elaborata|personalizado
électrique|electric|eléctrico|elektrisch|elettrica|elétrico
hypercar|hypercar|hiperdeportivo|Hypercar|hypercar|hipercarro
de luxe|luxury|de lujo|Luxus|di lusso|de luxo
muscle car|muscle car|muscle car|Muscle-Car|muscle car|muscle car
tout-terrain|off-road|todoterreno|Geländewagen|fuoristrada|off-road
pick-up|pickup|pick-up|Pick-up|pick-up|picape
berline|sedan|berlina|Limousine|berlina|sedã
sportive|sports|deportivo|Sportwagen|sportiva|esportivo
sportive ancienne|sports classic|deportivo clásico|klassischer Sportwagen|sportiva d’epoca|esportivo clássico
supercar|supercar|superdeportivo|Supersportwagen|supercar|supercarro
SUV|SUV|SUV|SUV|SUV|SUV
ambulance|ambulance|ambulancia|Krankenwagen|ambulanza|ambulância
chantier|construction|obras|Baustelle|cantiere|construção
ferme|farm|granja|Landwirtschaft|fattoria|fazenda
industrie|industrial|industrial|Industrie|industria|industrial
utilitaire|utility|utilitario|Nutzfahrzeug|di servizio|utilitário
pêche|fishing|pesca|Fischerei|pesca|pesca
voilier|sailboat|velero|Segelboot|barca a vela|veleiro
vedette|speedboat|lancha|Schnellboot|motoscafo|lancha
hydroglisseur|airboat|aerodeslizador|Sumpfboot|idroscivolante|aerobarco
yacht|yacht|yate|Yacht|yacht|iate
Remorque à bateau|Boat trailer|Remolque de barco|Bootsanhänger|Rimorchio per barca|Reboque de barco
Remorque {0}|{0} trailer|Remolque {0}|Anhänger {0}|Rimorchio {0}|Reboque {0}
Autres véhicules|Other vehicles|Otros vehículos|Andere Fahrzeuge|Altri veicoli|Outros veículos
Autres objets|Other objects|Otros objetos|Andere Objekte|Altri oggetti|Outros objetos
Plantes et rochers|Plants and rocks|Plantas y rocas|Pflanzen und Felsen|Piante e rocce|Plantas e rochas
Branche|Branch|Rama|Ast|Ramo|Galho
Rocher|Rock|Roca|Felsen|Roccia|Rocha
Cocotier|Coconut tree|Cocotero|Kokospalme|Palma da cocco|Coqueiro
Palmier|Palm tree|Palmera|Palme|Palma|Palmeira
Palétuvier|Mangrove|Mangle|Mangrove|Mangrovia|Mangue
Arbre|Tree|Árbol|Baum|Albero|Árvore
Buisson|Bush|Arbusto|Busch|Cespuglio|Arbusto
Plante|Plant|Planta|Pflanze|Pianta|Planta
Pot de fleurs|Flower pot|Maceta|Blumentopf|Vaso da fiori|Vaso de flores
Algues|Seaweed|Algas|Algen|Alghe|Algas
Coquillage|Seashell|Concha|Muschel|Conchiglia|Concha
Affaires de chantier et de route|Roadworks and street|Obras y carretera|Baustelle und Straße|Cantiere e strada|Obras e estrada
Cône|Cone|Cono|Leitkegel|Cono|Cone
Balise de chantier|Traffic drum|Baliza de obra|Leitbake|Barile segnaletico|Baliza de obra
Barrière|Barrier|Barrera|Absperrung|Barriera|Barreira
Borne|Bollard|Bolardo|Poller|Dissuasore|Balizador
Sacs de ciment|Cement bags|Sacos de cemento|Zementsäcke|Sacchi di cemento|Sacos de cimento
Projecteur de chantier|Work light|Foco de obra|Baustrahler|Faro da cantiere|Refletor de obra
Blocs|Blocks|Bloques|Blöcke|Blocchi|Blocos
Panneau de danger|Warning sign|Señal de peligro|Warnschild|Cartello di pericolo|Placa de perigo
Feu tricolore|Traffic light|Semáforo|Ampel|Semaforo|Semáforo
Lampadaire|Street light|Farola|Straßenlaterne|Lampione|Poste de luz
Bouton de passage piéton|Pedestrian crossing button|Botón de paso de peatones|Fußgängertaster|Pulsante pedonale|Botão de pedestre
Parcmètre|Parking meter|Parquímetro|Parkuhr|Parchimetro|Parquímetro
Échafaudage|Scaffolding|Andamio|Gerüst|Impalcatura|Andaime
Panneaux et affiches|Signs and posters|Carteles y pósteres|Schilder und Plakate|Cartelli e manifesti|Placas e cartazes
Panneau d’arrêt de bus|Bus stop sign|Señal de parada de autobús|Bushaltestellenschild|Cartello fermata bus|Placa de ponto de ônibus
Panneau stop|Stop sign|Señal de stop|Stoppschild|Cartello di stop|Placa de pare
Chevalet|Sandwich board|Caballete|Aufsteller|Cavalletto|Cavalete
Affiche|Poster|Póster|Plakat|Manifesto|Cartaz
Drapeau|Flag|Bandera|Flagge|Bandiera|Bandeira
Bannière|Banner|Pancarta|Banner|Striscione|Faixa de propaganda
Enseigne au néon|Neon sign|Letrero de neón|Neonschild|Insegna al neon|Letreiro de neon
Panneau|Sign|Cartel|Schild|Cartello|Placa de sinalização
Outils et bricolage|Tools and DIY|Herramientas y bricolaje|Werkzeug und Heimwerken|Attrezzi e fai da te|Ferramentas e bricolagem
Scie circulaire|Circular saw|Sierra circular|Kreissäge|Sega circolare|Serra circular
Scie à onglet|Mitre saw|Sierra ingletadora|Kappsäge|Troncatrice|Serra de esquadria
Scie|Saw|Sierra|Säge|Sega|Serra
Perceuse|Drill|Taladro|Bohrmaschine|Trapano|Furadeira
Clé à chocs|Impact wrench|Llave de impacto|Schlagschrauber|Avvitatore a impulsi|Chave de impacto
Balai|Broom|Escoba|Besen|Scopa|Vassoura
Râteau|Rake|Rastrillo|Rechen|Rastrello|Ancinho
Serpillière|Mop|Fregona|Wischmopp|Mocio|Esfregão
Truelle|Trowel|Paleta|Kelle|Cazzuola|Colher de pedreiro
Tournevis|Screwdriver|Destornillador|Schraubendreher|Cacciavite|Chave de fenda
Pince|Pliers|Alicates|Zange|Pinza|Alicate
Rouleau à peinture|Paint roller|Rodillo de pintura|Farbroller|Rullo|Rolo de pintura
Brosse|Brush|Cepillo|Bürste|Spazzola|Escova
Ruban adhésif|Tape|Cinta adhesiva|Klebeband|Nastro adesivo|Fita adesiva
Rallonge|Extension reel|Alargador|Kabeltrommel|Prolunga|Extensão elétrica
Boîte à outils|Toolbox|Caja de herramientas|Werkzeugkasten|Cassetta degli attrezzi|Caixa de ferramentas
Escabeau|Stepladder|Escalera|Trittleiter|Scala|Escada
Produit pour voiture|Car product|Producto para coche|Autopflegemittel|Prodotto per auto|Produto automotivo
Batterie|Battery|Batería|Batterie|Batteria|Bateria
Pneu|Tyre|Neumático|Reifen|Pneumatico|Pneu
Cric|Jack|Gato hidráulico|Wagenheber|Cric|Macaco hidráulico
Extincteur|Fire extinguisher|Extintor|Feuerlöscher|Estintore|Extintor
Arrosoir|Watering gear|Regadera|Gießkanne|Annaffiatoio|Regador
Aspirateur|Vacuum cleaner|Aspiradora|Staubsauger|Aspirapolvere|Aspirador
Câble|Wire|Cable|Kabel|Cavo|Cabo
Chaîne|Chain|Cadena|Kette|Catena|Corrente
Corde|Rope|Cuerda|Seil|Corda|Corda
Bâche|Tarp|Lona|Plane|Telo|Lona
Protection de travail|Work protection|Protección laboral|Schutzausrüstung|Protezione da lavoro|Equipamento de proteção
Machine|Machine|Máquina|Maschine|Macchinario|Máquina
Outil|Tool|Herramienta|Werkzeug|Attrezzo|Ferramenta
Armes et munitions|Weapons and ammo|Armas y munición|Waffen und Munition|Armi e munizioni|Armas e munição
Boîte de munitions|Ammo box|Caja de munición|Munitionskiste|Cassa di munizioni|Caixa de munição
Couteau|Knife|Cuchillo|Messer|Coltello|Faca
Menottes|Handcuffs|Esposas|Handschellen|Manette|Algemas
Matériel de chasse|Hunting gear|Material de caza|Jagdausrüstung|Attrezzatura da caccia|Equipamento de caça
Argent et valeurs|Money and valuables|Dinero y objetos de valor|Geld und Wertsachen|Denaro e valori|Dinheiro e valores
Argent|Cash|Dinero|Geld|Denaro|Dinheiro
Bijou|Jewel|Joya|Schmuck|Gioiello|Joia
Portefeuille|Wallet|Cartera|Brieftasche|Portafoglio|Carteira
Montre|Watch|Reloj de pulsera|Armbanduhr|Orologio da polso|Relógio de pulso
Distributeur de billets|Cash machine|Cajero automático|Geldautomat|Bancomat|Caixa eletrônico
Trophée|Trophy|Trofeo|Pokal|Trofeo|Troféu
Pièce|Coin|Moneda|Münze|Moneta|Moeda
Déchets|Rubbish|Basura|Müll|Rifiuti|Lixo
Benne|Dumpster|Contenedor de basura|Müllcontainer|Cassonetto|Caçamba
Poubelle|Bin|Cubo de basura|Mülleimer|Cestino|Lixeira
Tas de gravats|Rubble pile|Montón de escombros|Schutthaufen|Cumulo di macerie|Monte de entulho
Carton usagé|Used cardboard|Cartón usado|Altkarton|Cartone usato|Papelão usado
Sac-poubelle|Rubbish bag|Bolsa de basura|Müllsack|Sacco dell’immondizia|Saco de lixo
Déchet|Litter|Desecho|Abfall|Rifiuto|Detrito
Serviette en papier|Paper napkin|Servilleta de papel|Papierserviette|Tovagliolo di carta|Guardanapo
Boissons|Drinks|Bebidas|Getränke|Bevande|Bebidas
Bière|Beer|Cerveza|Bier|Birra|Cerveja
Vin|Wine|Vino|Wein|Vino|Vinho
Alcool|Liquor|Licor|Schnaps|Liquore|Bebida alcoólica
Cocktail|Cocktail|Cóctel|Cocktail|Cocktail|Coquetel
Café|Coffee|Café|Kaffee|Caffè|Café
Soda|Soda|Refresco|Limonade|Bibita|Refrigerante
Bouteille d’eau|Water bottle|Botella de agua|Wasserflasche|Bottiglia d’acqua|Garrafa d’água
Jus|Juice|Zumo|Saft|Succo|Suco
Boisson|Drink|Bebida|Getränk|Bevanda|Bebida
Gobelet|Cup|Vaso|Becher|Bicchiere di carta|Copo
Verre|Glass|Copa|Glas|Bicchiere|Copo de vidro
Bouteille|Bottle|Botella|Flasche|Bottiglia|Garrafa
Canette|Can|Lata|Dose|Lattina|Lata
Nourriture|Food|Comida|Essen|Cibo|Comida
Pizza|Pizza|Pizza|Pizza|Pizza|Pizza
Sandwich|Sandwich|Sándwich|Sandwich|Panino|Sanduíche
En-cas|Snack|Aperitivo|Snack|Spuntino|Lanche
Dessert|Dessert|Postre|Dessert|Dolce|Sobremesa
Conserve|Tinned food|Conserva|Konserve|Cibo in scatola|Enlatado
Viande|Meat|Carne|Fleisch|Carne|Carne
Fruits de mer|Seafood|Marisco|Meeresfrüchte|Frutti di mare|Frutos do mar
Fruits et légumes|Fruit and vegetables|Fruta y verdura|Obst und Gemüse|Frutta e verdura|Frutas e verduras
Pain|Bread|Pan|Brot|Pane|Pão
Gamelle|Pet food|Comida para mascotas|Tierfutter|Ciotola|Ração
Cartons et rangement|Boxes and storage|Cajas y almacenaje|Kartons und Aufbewahrung|Scatole e contenitori|Caixas e armazenamento
Boîte à chaussures|Shoebox|Caja de zapatos|Schuhkarton|Scatola da scarpe|Caixa de sapatos
Courrier|Mail|Correo|Post|Posta|Correspondência
Boîte aux lettres|Mailbox|Buzón|Briefkasten|Cassetta postale|Caixa de correio
Carton|Cardboard box|Caja de cartón|Karton|Scatola di cartone|Caixa de papelão
Caisse|Crate|Cajón|Kiste|Cassa|Caixote
Palette|Pallet|Palé|Palette|Pallet|Palete
Baril|Barrel|Barril|Fass|Barile|Barril
Seau|Bucket|Cubo|Eimer|Secchio|Balde
Panier|Basket|Cesta|Korb|Cesto|Cesta
Conteneur|Container|Contenedor|Container|Container|Contêiner
Glacière|Cooler|Nevera portátil|Kühlbox|Borsa frigo|Cooler
Terrarium|Terrarium|Terrario|Terrarium|Terrario|Terrário
Bac|Tub|Cubeta|Wanne|Vaschetta|Bacia
Étagère|Shelf|Estantería|Regal|Scaffale|Prateleira
Plage et loisirs|Beach and leisure|Playa y ocio|Strand und Freizeit|Spiaggia e tempo libero|Praia e lazer
Parasol|Parasol|Sombrilla|Sonnenschirm|Ombrellone|Guarda-sol
Transat|Sun lounger|Tumbona|Liegestuhl|Sdraio|Espreguiçadeira
Jouet|Toy|Juguete|Spielzeug|Giocattolo|Brinquedo
Bouée|Float|Flotador|Schwimmring|Salvagente|Boia
Ballon de plage|Beach ball|Pelota de playa|Wasserball|Pallone da spiaggia|Bola de praia
Planche|Board|Tabla|Brett|Tavola|Prancha
Pagaie|Paddle|Remo|Paddel|Pagaia|Remo
Matériel de pêche|Fishing gear|Material de pesca|Angelausrüstung|Attrezzatura da pesca|Equipamento de pesca
Matériel de plongée|Diving gear|Material de buceo|Tauchausrüstung|Attrezzatura da sub|Equipamento de mergulho
Gilet de sauvetage|Life jacket|Chaleco salvavidas|Schwimmweste|Giubbotto di salvataggio|Colete salva-vidas
Matériel de sport|Sports gear|Material deportivo|Sportgerät|Attrezzatura sportiva|Equipamento esportivo
Musculation|Gym equipment|Musculación|Fitnessgerät|Attrezzi da palestra|Musculação
Instrument de musique|Musical instrument|Instrumento musical|Musikinstrument|Strumento musicale|Instrumento musical
Jeu|Game|Juego|Spiel|Gioco|Jogo
Barbecue|Barbecue|Barbacoa|Grill|Barbecue|Churrasqueira
Ballon|Balloon|Globo|Ballon|Palloncino|Balão
Matériel de piscine|Pool gear|Material de piscina|Poolzubehör|Attrezzatura da piscina|Equipamento de piscina
Tente|Tent|Tienda de campaña|Zelt|Tenda|Barraca
Affaires personnelles|Personal items|Objetos personales|Persönliche Dinge|Effetti personali|Objetos pessoais
Crème|Lotion|Crema|Creme|Crema|Creme
Maquillage|Make-up|Maquillaje|Schminke|Trucco|Maquiagem
Cigarettes|Cigarettes|Cigarrillos|Zigaretten|Sigarette|Cigarros
Briquet|Lighter|Mechero|Feuerzeug|Accendino|Isqueiro
Tabac|Tobacco|Tabaco|Tabak|Tabacco|Tabaco
Médicaments|Medicine|Medicamentos|Medikamente|Medicinali|Remédios
Drogue|Drugs|Droga|Drogen|Droga|Drogas
Sac à dos|Backpack|Mochila|Rucksack|Zaino|Mochila
Valise|Suitcase|Maleta|Koffer|Valigia|Mala
Sac en papier|Paper bag|Bolsa de papel|Papiertüte|Sacchetto di carta|Saco de papel
Sac|Bag|Bolso|Tasche|Borsa|Bolsa
Serviette|Towel|Toalla|Handtuch|Asciugamano|Toalha
Casque|Headwear|Gorro o casco|Kopfbedeckung|Copricapo|Chapéu ou capacete
Chaussures|Shoes|Zapatos|Schuhe|Scarpe|Sapatos
Lunettes|Glasses|Gafas|Brille|Occhiali|Óculos
Vêtement|Clothing|Ropa|Kleidung|Vestito|Roupa
Clés|Keys|Llaves|Schlüssel|Chiavi|Chaves
Livre|Book|Libro|Buch|Libro|Livro
Magazine|Magazine|Revista|Zeitschrift|Rivista|Revista
De quoi écrire|Stationery|Material de escritura|Schreibzeug|Cancelleria|Material de escrita
Toilette|Toiletries|Aseo|Körperpflege|Igiene|Higiene
Pour animaux|Pet supplies|Para mascotas|Tierbedarf|Per animali|Para animais
Appareils|Appliances|Aparatos|Geräte|Apparecchi|Aparelhos
Ordinateur portable|Laptop|Portátil|Laptop|Portatile|Notebook
Ordinateur|Computer|Ordenador|Computer|Computer|Computador
Télécommande|Remote control|Mando a distancia|Fernbedienung|Telecomando|Controle remoto
Télé|TV|Tele|Fernseher|TV|TV
Casque audio|Headphones|Auriculares|Kopfhörer|Cuffie|Fones de ouvido
Sono|Sound system|Equipo de sonido|Musikanlage|Impianto audio|Aparelho de som
Caméra de surveillance|Security camera|Cámara de vigilancia|Überwachungskamera|Telecamera di sorveglianza|Câmera de segurança
Console de jeu|Games console|Consola|Spielkonsole|Console|Videogame
Climatisation|Air conditioning|Aire acondicionado|Klimaanlage|Climatizzatore|Ar-condicionado
Boîtier électrique|Electrical box|Cuadro eléctrico|Stromkasten|Quadro elettrico|Quadro elétrico
Distributeur|Vending machine|Máquina expendedora|Verkaufsautomat|Distributore|Máquina de vendas
Frigo|Fridge|Frigorífico|Kühlschrank|Frigorifero|Geladeira
Électroménager|Kitchen appliance|Electrodoméstico|Haushaltsgerät|Elettrodomestico|Eletrodoméstico
Antenne|Antenna|Antena|Antenne|Antenna|Antena
Disque|Disc|Disco|Tonträger|Disco|Disco
Interrupteur|Switch|Interruptor|Schalter|Interruttore|Interruptor
Écran|Screen|Pantalla|Bildschirm|Schermo|Tela
Bougie|Candle|Vela|Kerze|Candela|Vela
Lampe|Lamp|Lámpara|Lampe|Lampada|Luminária
Portes et clôtures|Doors and fences|Puertas y vallas|Türen und Zäune|Porte e recinzioni|Portas e cercas
Portail|Gate|Portón|Tor|Cancello|Portão
Porte|Door|Puerta|Tür|Porta|Porta
Fenêtre|Window|Ventana|Fenster|Finestra|Janela
Clôture|Fence|Valla|Zaun|Recinzione|Cerca
Morceau de bâtiment|Building part|Parte de edificio|Gebäudeteil|Pezzo di edificio|Parte de prédio
Meubles et maison|Furniture and home|Muebles y hogar|Möbel und Haushalt|Mobili e casa|Móveis e casa
Chaise|Chair|Silla|Stuhl|Sedia|Cadeira
Canapé|Sofa|Sofá|Sofa|Divano|Sofá
Banc|Bench|Banco|Bank|Panchina|Banco de praça
Table|Table|Mesa|Tisch|Tavolo|Mesa
Bureau|Desk|Escritorio|Schreibtisch|Scrivania|Escrivaninha
Lit|Bed|Cama|Bett|Letto|Cama
Coussin|Cushion|Cojín|Kissen|Cuscino|Almofada
Meuble de rangement|Storage unit|Mueble de almacenaje|Schrank|Mobile contenitore|Armário
Comptoir|Counter|Mostrador|Theke|Bancone|Balcão
Sanitaire|Bathroom fixture|Sanitario|Sanitär|Sanitario|Louça sanitária
Tapis|Rug|Alfombra|Teppich|Tappeto|Tapete
Tableau|Picture frame|Cuadro|Wandbild|Quadro|Quadro
Décoration|Decoration|Decoración|Dekoration|Decorazione|Decoração
Vaisselle|Tableware|Vajilla|Geschirr|Stoviglie|Louça
Horloge|Clock|Reloj|Uhr|Orologio|Relógio
Chariot|Trolley|Carrito|Wagen|Carrello|Carrinho
Bombe|Spray can|Espray|Sprühdose|Bomboletta|Spray
Papiers|Papers|Papeles|Papiere|Carte|Papéis
Palme|Flipper|Aleta|Schwimmflosse|Pinna|Nadadeira
Boutiques|Shops|Tiendas|Geschäfte|Negozi|Lojas
Débris|Debris|Escombros|Trümmer|Detriti|Destroços
Coffre-fort|Safe|Caja fuerte|Tresor|Cassaforte|Cofre
Boîte ou pile|Box or stack|Caja o pila|Kiste oder Stapel|Scatola o pila|Caixa ou pilha
Plus vite|Faster|Más rápido|Schneller|Più veloce|Mais rápido
sur #0|of #0|de #0|von #0|di #0|de #0
Flash blanc|White flash|Flash blanco|Weißer Blitz|Flash bianco|Flash branco
Flash noir|Black flash|Flash negro|Schwarzer Blitz|Flash nero|Flash preto
Flashs|Flashes|Flashes|Blitze|Flash|Flashes
L’image devient blanche d’un coup, puis revient|The picture suddenly turns white, then comes back|La imagen se vuelve blanca de golpe y luego vuelve|Das Bild wird schlagartig weiß und kommt dann zurück|L’immagine diventa bianca di colpo, poi torna|A imagem fica branca de repente e depois volta
L’image passe au noir un court instant, puis revient|The picture goes black for a moment, then comes back|La imagen pasa a negro un instante y luego vuelve|Das Bild wird kurz schwarz und kommt dann zurück|L’immagine diventa nera per un attimo, poi torna|A imagem fica preta por um instante e depois volta
L’image devient blanche ou noire un court instant : beau sur une coupe ou sur une basse. Le panneau de droite règle sa durée et la façon dont il arrive et repart.|The picture turns white or black for a moment: great on a cut or on a bass hit. The panel on the right sets how long it lasts and how it comes and goes.|La imagen se vuelve blanca o negra un instante: queda bien en un corte o en un golpe de bajo. El panel de la derecha ajusta su duración y cómo llega y se va.|Das Bild wird kurz weiß oder schwarz: schön auf einem Schnitt oder einem Bassschlag. Rechts stellst du ein, wie lange er dauert und wie er kommt und geht.|L’immagine diventa bianca o nera per un attimo: bello su un taglio o su un colpo di basso. Il pannello a destra regola la durata e come arriva e se ne va.|A imagem fica branca ou preta por um instante: ótimo em um corte ou em uma batida de grave. O painel da direita ajusta a duração e como ele chega e vai embora.
À pied, {0}|On foot, {0}|A pie, {0}|Zu Fuß, {0}|A piedi, {0}|A pé, {0}
Tire vers le haut pour agrandir les pistes|Drag up to make the tracks taller|Arrastra hacia arriba para agrandar las pistas|Nach oben ziehen, um die Spuren zu vergrößern|Trascina verso l’alto per ingrandire le tracce|Arraste para cima para aumentar as faixas
Performances|Performance|Rendimiento|Leistung|Prestazioni|Desempenho
Admission d’air|Air intake|Admisión de aire|Luftansaugung|Presa d’aria motore|Admissão de ar
Gomme des pneus|Tyre compound|Compuesto de neumáticos|Reifenmischung|Mescola pneumatici|Composto dos pneus
Lame arrière|Rear splitter|Splitter trasero|Hecksplitter|Splitter posteriore|Splitter traseiro
Lame de bas de caisse|Skirt splitter|Splitter lateral|Seitensplitter|Splitter laterale|Splitter lateral
Entourage des vitres|Window trim|Marcos de ventanillas|Fensterrahmen|Cornici dei finestrini|Moldura dos vidros
Élargisseurs|Wheel spacers|Separadores de rueda|Spurverbreiterungen|Distanziali|Espaçadores de roda
Essuie-glaces|Wipers|Limpiaparabrisas|Scheibenwischer|Tergicristalli|Limpadores
Boulons de roue|Lug nuts|Tuercas de rueda|Radmuttern|Bulloni ruota|Porcas de roda
Détails du pare-chocs avant|Front bumper details|Detalles del parachoques delantero|Details der Frontstoßstange|Dettagli paraurti anteriore|Detalhes do para-choque dianteiro
Détails du pare-chocs arrière|Rear bumper details|Detalles del parachoques trasero|Details der Heckstoßstange|Dettagli paraurti posteriore|Detalhes do para-choque traseiro
Détails de la calandre|Grille details|Detalles de la parrilla|Kühlergrill-Details|Dettagli calandra|Detalhes da grade
Détails des rétroviseurs|Mirror details|Detalles de los retrovisores|Spiegeldetails|Dettagli specchietti|Detalhes dos retrovisores
Couleur des phares|Headlight colour|Color de los faros|Scheinwerferfarbe|Colore dei fari|Cor dos faróis
Teinte des clignotants avant|Front indicator tint|Tinte de intermitentes delanteros|Tönung der vorderen Blinker|Tinta frecce anteriori|Tom das setas dianteiras
Teinte des clignotants arrière|Rear indicator tint|Tinte de intermitentes traseros|Tönung der hinteren Blinker|Tinta frecce posteriori|Tom das setas traseiras
Motif du pare-brise|Windscreen pattern|Diseño del parabrisas|Frontscheibenmuster|Motivo del parabrezza|Padrão do para-brisa
Motif des vitres|Window pattern|Diseño de las ventanillas|Fenstermuster|Motivo dei finestrini|Padrão dos vidros
Autocollant des phares|Headlight sticker|Pegatina de los faros|Scheinwerfer-Aufkleber|Adesivo dei fari|Adesivo dos faróis
Autocollant de pare-brise|Windscreen sticker|Pegatina del parabrisas|Frontscheiben-Aufkleber|Adesivo del parabrezza|Adesivo do para-brisa
Autocollant des vitres de côté|Side window sticker|Pegatina de las ventanillas|Seitenscheiben-Aufkleber|Adesivo dei finestrini laterali|Adesivo dos vidros laterais
Autocollant de caisse|Body sticker|Pegatina de la carrocería|Karosserie-Aufkleber|Adesivo della carrozzeria|Adesivo da carroceria
Logos de portières|Door logos|Logotipos de las puertas|Türlogos|Loghi delle portiere|Logos das portas
Autocollant de pare-chocs avant|Front bumper sticker|Pegatina del parachoques delantero|Aufkleber der Frontstoßstange|Adesivo paraurti anteriore|Adesivo do para-choque dianteiro
Autocollant de hayon|Tailgate sticker|Pegatina del portón|Heckklappen-Aufkleber|Adesivo del portellone|Adesivo da tampa traseira
Autocollant d’aileron|Spoiler sticker|Pegatina del alerón|Spoiler-Aufkleber|Adesivo dell’alettone|Adesivo do aerofólio
Autocollant des jantes|Rim sticker|Pegatina de las llantas|Felgenaufkleber|Adesivo dei cerchi|Adesivo das rodas
Levier de vitesses|Gear lever|Palanca de cambios|Schalthebel|Leva del cambio|Alavanca de câmbio
Pommeau|Gear knob|Pomo|Schaltknauf|Pomello|Manopla de câmbio
Deuxième couleur des jantes|Second rim colour|Segundo color de llantas|Zweite Felgenfarbe|Secondo colore dei cerchi|Segunda cor das rodas
Rebord des jantes|Rim lip|Borde de las llantas|Felgenrand|Bordo dei cerchi|Borda das rodas
Classique|Classic|Clásico|Klassisch|Classica|Clássico
Brillante|Gloss|Brillante|Glänzend|Lucida|Brilhante
Satin|Satin|Satinado|Seidenmatt|Satinata|Acetinado
Mate|Matte|Mate|Matt|Opaca|Fosco
Métallisée|Metallic|Metalizado|Metallic|Metallizzata|Metálico
Métallisée premium|Premium metallic|Metalizado prémium|Premium-Metallic|Metallizzata premium|Metálico premium
Métallisée fine|Fine metallic|Metalizado fino|Feines Metallic|Metallizzata fine|Metálico fino
Métallisée légère|Light metallic|Metalizado suave|Leichtes Metallic|Metallizzata leggera|Metálico leve
Métallisée satinée|Satin metallic|Metalizado satinado|Seidenmattes Metallic|Metallizzata satinata|Metálico acetinado
Métallisée mate|Matte metallic|Metalizado mate|Mattes Metallic|Metallizzata opaca|Metálico fosco
Nacrée|Pearlescent|Perlado|Perlglanz|Perlata|Perolado
Pailletée|Metal flake|Con escamas|Metalflake|Metalflake|Metal flake
Pailletée gros grains|Coarse metal flake|Escamas gruesas|Grobes Metalflake|Metalflake grosso|Metal flake grosso
Pailletée dense|Dense metal flake|Escamas densas|Dichtes Metalflake|Metalflake denso|Metal flake denso
Candy|Candy|Candy|Candy|Candy|Candy
Arc-en-ciel|Rainbow|Arcoíris|Regenbogen|Arcobaleno|Arco-íris
Candy foncée|Dark candy|Candy oscuro|Dunkles Candy|Candy scura|Candy escuro
Chrome|Chrome|Cromo|Chrom|Cromo|Cromado
Or|Gold|Oro|Gold|Oro|Ouro
Aluminium poli|Polished aluminium|Aluminio pulido|Poliertes Aluminium|Alluminio lucidato|Alumínio polido
Acier satiné|Satin steel|Acero satinado|Seidenmatter Stahl|Acciaio satinato|Aço acetinado
Acier brut|Raw steel|Acero en bruto|Roher Stahl|Acciaio grezzo|Aço bruto
Aluminium brut|Raw aluminium|Aluminio en bruto|Rohes Aluminium|Alluminio grezzo|Alumínio bruto
Chrome teinté|Tinted chrome|Cromo tintado|Getöntes Chrom|Cromo colorato|Cromado colorido
Métal teinté|Tinted metal|Metal tintado|Getöntes Metall|Metallo colorato|Metal colorido
Carbone|Carbon fibre|Carbono|Carbon|Carbonio|Carbono
Carbone forgé|Forged carbon|Carbono forjado|Geschmiedetes Carbon|Carbonio forgiato|Carbono forjado
Plastique noir|Black plastic|Plástico negro|Schwarzer Kunststoff|Plastica nera|Plástico preto
Classique texturée|Textured classic|Clásico texturizado|Klassisch strukturiert|Classica ruvida|Clássico texturizado
Satin texturé|Textured satin|Satinado texturizado|Seidenmatt strukturiert|Satinata ruvida|Acetinado texturizado
Mate texturée|Textured matte|Mate texturizado|Matt strukturiert|Opaca ruvida|Fosco texturizado
Caméléon lisse|Smooth chameleon|Camaleón liso|Glattes Chamäleon|Camaleonte liscia|Camaleão liso
Caméléon métallisé|Metallic chameleon|Camaleón metalizado|Metallic-Chamäleon|Camaleonte metallizzata|Camaleão metálico
Caméléon pailleté|Metal flake chameleon|Camaleón con escamas|Metalflake-Chamäleon|Camaleonte metalflake|Camaleão metal flake
Première couleur intérieure|First interior colour|Primer color interior|Erste Innenraumfarbe|Primo colore interno|Primeira cor do interior
Deuxième couleur intérieure|Second interior colour|Segundo color interior|Zweite Innenraumfarbe|Secondo colore interno|Segunda cor do interior
Troisième couleur intérieure|Third interior colour|Tercer color interior|Dritte Innenraumfarbe|Terzo colore interno|Terceira cor do interior
Quatrième couleur intérieure|Fourth interior colour|Cuarto color interior|Vierte Innenraumfarbe|Quarto colore interno|Quarta cor do interior
Bleu glacé|Ice blue|Azul hielo|Eisblau|Blu ghiaccio|Azul gelo
Blanc chaud|Warm white|Blanco cálido|Warmweiß|Bianco caldo|Branco quente
Halogène|Halogen|Halógeno|Halogen|Alogeno|Halógeno
Halogène doré|Golden halogen|Halógeno dorado|Goldenes Halogen|Alogeno dorato|Halógeno dourado
Mes véhicules|My vehicles|Mis vehículos|Meine Fahrzeuge|I miei veicoli|Meus veículos
Ton véhicule n’a pas pu être écrit sur le disque.|Your vehicle couldn’t be written to the disk.|No se pudo guardar tu vehículo en el disco.|Dein Fahrzeug konnte nicht auf die Festplatte geschrieben werden.|Impossibile scrivere il tuo veicolo su disco.|Não foi possível gravar seu veículo no disco.
Tes véhicules enregistrés ne sont pas encore lus : réessaie dans un instant.|Your saved vehicles aren’t loaded yet: try again in a moment.|Tus vehículos guardados aún no se han cargado: inténtalo en un momento.|Deine gespeicherten Fahrzeuge sind noch nicht geladen: Versuch es gleich noch einmal.|I tuoi veicoli salvati non sono ancora caricati: riprova tra un attimo.|Seus veículos salvos ainda não foram carregados: tente de novo daqui a pouco.
{0} est enregistré dans Mes véhicules.|{0} is saved in My vehicles.|{0} se ha guardado en Mis vehículos.|{0} ist in Meine Fahrzeuge gespeichert.|{0} è salvato in I miei veicoli.|{0} foi salvo em Meus veículos.
Aucun pour l’instant|None yet|Ninguno por ahora|Noch keine|Ancora nessuno|Nenhum por enquanto
{0} pour le faire apparaître, le renommer ou le supprimer.|{0} to spawn, rename or delete it.|{0} para hacerlo aparecer, renombrarlo o eliminarlo.|{0}, um es erscheinen zu lassen, umzubenennen oder zu löschen.|{0} per farlo apparire, rinominarlo o eliminarlo.|{0} para fazê-lo aparecer, renomear ou excluir.
Faire apparaître|Spawn|Hacer aparecer|Erscheinen lassen|Fai apparire|Fazer aparecer
Il arrive devant toi, tel que tu l’as enregistré.|It appears in front of you, just as you saved it.|Aparece delante de ti, tal como lo guardaste.|Es erscheint vor dir, genau so, wie du es gespeichert hast.|Appare davanti a te, proprio come l’hai salvato.|Ele aparece na sua frente, do jeito que você salvou.
Remplacer par l’actuel|Replace with the current one|Reemplazar por el actual|Durch das aktuelle ersetzen|Sostituisci con quello attuale|Substituir pelo atual
Enregistre à sa place la tenue du véhicule que tu personnalises.|Saves the setup of the vehicle you’re customising in its place.|Guarda en su lugar la configuración del vehículo que estás personalizando.|Speichert stattdessen die Ausstattung des Fahrzeugs, das du gerade anpasst.|Salva al suo posto l’allestimento del veicolo che stai personalizzando.|Salva no lugar dele a configuração do veículo que você está personalizando.
Renommer|Rename|Renombrar|Umbenennen|Rinomina|Renomear
Supprimer|Delete|Eliminar|Löschen|Elimina|Excluir
Véhicule supprimé de la liste.|Vehicle removed from the list.|Vehículo eliminado de la lista.|Fahrzeug aus der Liste gelöscht.|Veicolo eliminato dalla lista.|Veículo excluído da lista.
▲ ▼ changent la lettre, ◄ ► déplacent, L1 efface, ✕ pour garder.|▲ ▼ change the letter, ◄ ► move, L1 erases, ✕ to keep.|▲ ▼ cambian la letra, ◄ ► mueven, L1 borra, ✕ para guardar.|▲ ▼ ändern den Buchstaben, ◄ ► bewegen, L1 löscht, ✕ zum Behalten.|▲ ▼ cambiano la lettera, ◄ ► spostano, L1 cancella, ✕ per confermare.|▲ ▼ mudam a letra, ◄ ► movem, L1 apaga, ✕ para manter.
Écris au clavier. Entrée pour garder, Échap pour annuler.|Type on the keyboard. Enter to keep, Esc to cancel.|Escribe con el teclado. Intro para guardar, Esc para cancelar.|Tippe auf der Tastatur. Enter zum Behalten, Esc zum Abbrechen.|Scrivi con la tastiera. Invio per confermare, Esc per annullare.|Digite no teclado. Enter para manter, Esc para cancelar.
Garniture {0}|Trim {0}|Tapizado {0}|Verkleidung {0}|Rivestimento {0}|Acabamento interno {0}
Tout au maximum|Max everything|Todo al máximo|Alles auf Maximum|Tutto al massimo|Tudo no máximo
Installée|Fitted|Instalado|Eingebaut|Installato|Instalado
En conduisant, elle se déclenche avec la touche de capacité du véhicule.|While driving, trigger it with the vehicle ability button.|Al conducir, se activa con el botón de habilidad del vehículo.|Beim Fahren löst du es mit der Fähigkeitstaste des Fahrzeugs aus.|Alla guida si attiva con il tasto abilità del veicolo.|Ao dirigir, é ativado com o botão de habilidade do veículo.
Texte de la plaque|Plate text|Texto de la matrícula|Kennzeichentext|Testo della targa|Texto da placa
Vide|Empty|Vacía|Leer|Vuota|Vazia
Écris ce que tu veux, huit caractères au plus.|Write anything you like, up to eight characters.|Escribe lo que quieras, ocho caracteres como máximo.|Schreib, was du willst, höchstens acht Zeichen.|Scrivi quello che vuoi, al massimo otto caratteri.|Escreva o que quiser, no máximo oito caracteres.
Tout est au maximum.|Everything is maxed out.|Todo está al máximo.|Alles ist auf Maximum.|Tutto è al massimo.|Tudo está no máximo.
Finition|Finish|Acabado|Finish|Finitura|Acabamento
Reflets|Pearlescent|Reflejos|Perlglanz|Riflessi|Perolado
La teinte de la peinture.|The paint colour.|El color de la pintura.|Der Farbton des Lacks.|La tinta della vernice.|A cor da pintura.
Mate, satinée, métallisée, chromée, carbone…|Matte, satin, metallic, chrome, carbon…|Mate, satinado, metalizado, cromado, carbono…|Matt, seidenmatt, metallic, Chrom, Carbon…|Opaca, satinata, metallizzata, cromata, carbonio…|Fosco, acetinado, metálico, cromado, carbono…
La couleur qui brille à la lumière.|The colour that shines in the light.|El color que brilla con la luz.|Die Farbe, die im Licht glänzt.|Il colore che brilla alla luce.|A cor que brilha na luz.
Sans effet sur cette finition : choisis-en une métallisée, nacrée ou pailletée.|No effect on this finish: pick a metallic, pearlescent or metal flake one.|Sin efecto en este acabado: elige uno metalizado, perlado o con escamas.|Ohne Wirkung bei diesem Finish: Wähle Metallic, Perlglanz oder Metalflake.|Nessun effetto su questa finitura: scegline una metallizzata, perlata o metalflake.|Sem efeito neste acabamento: escolha um metálico, perolado ou metal flake.
Enregistrer ce véhicule|Save this vehicle|Guardar este vehículo|Dieses Fahrzeug speichern|Salva questo veicolo|Salvar este veículo
Assortis à la couleur|Matching the colour|A juego con el color|Passend zur Farbe|Abbinati al colore|Combinando com a cor
Niveau {0}|Level {0}|Nivel {0}|Stufe {0}|Livello {0}|Nível {0}
Turbo et compresseur|Turbo and supercharger|Turbo y compresor|Turbo und Kompressor|Turbo e compressore|Turbo e compressor
Ceux que tu as enregistrés, avec toutes leurs pièces et leur plaque.|The ones you saved, with all their parts and their plate.|Los que has guardado, con todas sus piezas y su matrícula.|Die du gespeichert hast, mit allen Teilen und Kennzeichen.|Quelli che hai salvato, con tutti i pezzi e la targa.|Os que você salvou, com todas as peças e a placa.
Dans Personnaliser, choisis « Enregistrer ce véhicule » : il apparaîtra ici.|In Customise, choose “Save this vehicle”: it will show up here.|En Personalizar, elige «Guardar este vehículo»: aparecerá aquí.|Wähle unter Anpassen „Dieses Fahrzeug speichern“: Es erscheint dann hier.|In Personalizza, scegli «Salva questo veicolo»: apparirà qui.|Em Personalizar, escolha “Salvar este veículo”: ele aparecerá aqui.
Le moteur, la boîte, l’admission, le turbo et les freins les plus forts que ce véhicule accepte.|The strongest engine, gearbox, intake, turbo and brakes this vehicle accepts.|El motor, la caja, la admisión, el turbo y los frenos más potentes que admite este vehículo.|Motor, Getriebe, Ansaugung, Turbo und Bremsen in der stärksten Ausführung, die dieses Fahrzeug annimmt.|Il motore, il cambio, la presa d’aria, il turbo e i freni più potenti che questo veicolo accetta.|O motor, o câmbio, a admissão, o turbo e os freios mais fortes que este veículo aceita.
Sa couleur, sa finition et ses reflets.|Its colour, finish and pearlescent.|Su color, su acabado y sus reflejos.|Farbe, Finish und Perlglanz.|Il colore, la finitura e i riflessi.|A cor, o acabamento e o perolado.
Sa couleur et sa finition.|Its colour and finish.|Su color y su acabado.|Farbe und Finish.|Il colore e la finitura.|A cor e o acabamento.
Avec toutes ses pièces et sa plaque. Tu le retrouveras dans Mes véhicules.|With all its parts and its plate. You’ll find it in My vehicles.|Con todas sus piezas y su matrícula. Lo encontrarás en Mis vehículos.|Mit allen Teilen und Kennzeichen. Du findest es unter Meine Fahrzeuge.|Con tutti i pezzi e la targa. Lo ritroverai in I miei veicoli.|Com todas as peças e a placa. Você o encontrará em Meus veículos.
signature|signature|firma|Signatur|firma|assinatura
calcul|compute|cálculo|Berechnung|calcolo|cálculo
`;
