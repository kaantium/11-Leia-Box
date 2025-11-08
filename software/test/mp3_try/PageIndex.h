const char MAIN_page[] PROGMEM = R"=====(
<!DOCTYPE html>
<html>
  <head>
    <meta name="viewport" content="width=device-width, initial-scale=1">
    <title>ESP32 DFPlayer Mini Web Server</title>
    <style>
      html {
        font-family: Arial;
        display: inline-block;
        margin: 0px auto;
        text-align: center;
      }

      h1 { font-size: 2.0rem; color:#2980b9;}
      
      .button {
        display: inline-block;
        padding: 5px 15px;
        font-size: 12px;
        font-weight: bold;
        cursor: pointer;
        text-align: center;
        text-decoration: none;
        outline: none;
        color: #fff;
        border: none;
        border-radius: 12px;
        box-shadow: 0 2.5px #999;
      }
      .button:active {
        box-shadow: 0 1px #666;
        transform: translateY(2px);
      }
      
      .button-pause {background-color: #f8b24f;}
      .button-pause:hover {background-color: #dda049;}
      
      .button-volumeDown {background-color: #0a97b0;}
      .button-volumeDown:hover {background-color: #0b889e;}
      
      .button-prev {background-color: #1b6ca8;}
      .button-prev:hover {background-color: #185b8f;}
      
      .button-play {background-color: #499e31; padding: 10px 15px; border-radius: 20px;}
      .button-play:hover {background-color: #3c8228;}
      
      .button-next {background-color: #1b6ca8;}
      .button-next:hover {background-color: #185b8f;}
      
      .button-volumeUp {background-color: #0a97b0;}
      .button-volumeUp:hover {background-color: #0b889e;}
      
      .button-stop {background-color: #e74c3c;}
      .button-stop:hover {background-color: #c0392b;}
    </style>
  </head>
  
  <body>
    <div>
      <h1>ESP32 DFPlayer Mini</h1>
      <br>
      
      
      <button class="button button-volumeDown" onclick="sendData('VD')">VOLUME -</button>
      <button class="button button-volumeUp" onclick="sendData('VU')">VOLUME +</button>
      <br><br>
      <button class="button button-prev" onclick="sendData('PV')">PREV</button>
      <button class="button button-play" onclick="sendData('PY')">PLAY</button>
      <button class="button button-next" onclick="sendData('NT')">NEXT</button>
      <br><br>
      <button class="button button-pause" onclick="sendData('PE')">PAUSE</button>
      <button class="button button-stop" onclick="sendData('SP')">STOP</button><br>
    </div>

    <br>
    
    <p id="play_status">Status : Please wait...</p>
    <p id="volume">Volume : Please wait...</p>

    <script>
      // Call the sendData() function.
      sendData("Get");
      
      //________________________________________________________________________________ sendData()
      function sendData(CMD) {
        if (window.XMLHttpRequest) {
          // code for IE7+, Firefox, Chrome, Opera, Safari
          xmlhttp = new XMLHttpRequest();
        } else {
          // code for IE6, IE5
          xmlhttp = new ActiveXObject("Microsoft.XMLHTTP");
        }
        xmlhttp.onreadystatechange = function() {
          if (this.readyState == 4 && this.status == 200) {
            let get_Data = this.responseText;
            const myArrayData = get_Data.split(",");

            if (myArrayData[0] == "Data") {
              if (myArrayData[1] == "0") {
                document.getElementById("play_status").innerHTML = "Status : Stop";
              } else if (myArrayData[1] == "1") {
                document.getElementById("play_status").innerHTML = "Status : Playing";
              } else if (myArrayData[1] == "2") {
                document.getElementById("play_status").innerHTML = "Status : Pause";
              } 
              
              document.getElementById("volume").innerHTML = "Volume : " + myArrayData[2];
            } else if (myArrayData[0] == "Sta") {
              if (myArrayData[1] == "0") {
                document.getElementById("play_status").innerHTML = "Status : Stop";
              } else if (myArrayData[1] == "1") {
                document.getElementById("play_status").innerHTML = "Status : Playing";
              } else if (myArrayData[1] == "2") {
                document.getElementById("play_status").innerHTML = "Status : Pause";
              } 
            } else if (myArrayData[0] == "Vlm") {
              document.getElementById("volume").innerHTML = "Volume : " + myArrayData[1];
            }
          }  
        };
        xmlhttp.open("GET", "setPLAYER?PLAYERCMD="+CMD, true);
        xmlhttp.send(); 
      }
      //________________________________________________________________________________
    </script>
  </body>
</html>
)=====";