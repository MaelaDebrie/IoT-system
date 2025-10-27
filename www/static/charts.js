 // Regularly gets latest light level reading from database and plots using Google charts
 
 // Load the Visualization API and the corechart package.
 google.charts.load('current', {'packages':['corechart']});

 // Set a callback to run when the Google Visualization API is loaded.
 google.charts.setOnLoadCallback(initializeChart);

 let dtable, chart;
 // Set chart options
 var options = {'title':'Niveau de lumière',
                'width':750,
                'height':300,
                'backgroundColor':'#fcebd0',
                colors:['#f87d6d','#e89343'],
                'vAxis': {
                    'maxValue':'100',
                    'minValue':'0',
                    'gridlines': {'color': '#3c3d7397'}
                },
                'hAxis': {
                    'format': 'd/M HH:mm:ss',
                    'gridlines': {
                        'color': '#3c3d7397',
                    },
                    'slantedText': 'true',
                    'baselineColor': '#3c3d7397'
                }
              };

 function initializeChart() {

   // Create the data table.
   dtable = new google.visualization.DataTable();
   dtable.addColumn('datetime', 'Time'); 
   dtable.addColumn('number', 'PIR');
   dtable.addColumn('number', 'Buzzer');


   // Instantiate and draw our chart, passing in some options.
   chart = new google.visualization.LineChart(document.getElementById('chart_div'));
   chart.draw(dtable, options); 
 }

 // to add a new set of data 
 function addData(newEntry) { 
    dtable.addRow([new Date(newEntry.time), Number(newEntry.PIRlightlevel), Number(newEntry.Buzlightlevel)]);
    chart.draw(dtable,options);
 }

 function fetchData() {
  fetch('/data') // fetch with GET request (via flask)
      .then(response => response.json())
      .then(data => { // data received via app.py in json format
          addData(data[data.length-1]); // plot most recent reading
      })
      .catch(error => console.error('Error fetching data:', error));
}

// Call it every 30 seconds
setInterval(fetchData, 30000);