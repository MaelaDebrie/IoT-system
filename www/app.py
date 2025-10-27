# creation of web app using Flask

#!/usr/bin/env python
from flask import Flask, render_template, redirect, url_for, jsonify
import json

app = Flask(__name__)

# home page
@app.route("/")
def index():
    return render_template('index.html')

# route for fetch request from client to get new data for chart
@app.route('/data')
def get_data():
    with open('./database/db.json') as f: 
        data = json.load(f)
    return jsonify(data)
