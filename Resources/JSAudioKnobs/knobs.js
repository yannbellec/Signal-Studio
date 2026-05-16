/********************************* 
JS Audio Knobs by Colin Bone Dodds
*********************************/

let madeGlobalEventHandlers = false; //checked during each Knob class instantiation. Only the first instantiation creates the event handlers.

let knobInUse = {
  id: "",
  initY: 0,
  currentKnob: {}
};

class Knob {
  constructor({
    id = "knob1",
    lowVal = 0,
    highVal = 100,
    value = 0,
    size = "medium",
    sensitivity = 1,
    type = "LittlePhatty",
    label = true,
    lblTxtColor = "silver",
    displayScale = 1
  }) {
    this.id = id;
    this.lowVal = lowVal;
    this.highVal = highVal;
    if (value > highVal) {
      this.currentValue = highVal;
    } else if (value < lowVal) {
      this.currentValue = lowVal;
    } else {
      this.currentValue = value;
    }
    this.sensitivity = sensitivity;
    this.scaler = 100 / (this.highVal - this.lowVal);
    this.type = type;
    this.label = label;
    this.lblTxtColor = lblTxtColor;
    if (size == "xlarge") {
      this.size = 128;
    } else if (size == "large") {
      this.size = 85;
    } else if (size == "medium") {
      this.size = 50;
    } else if (size == "small") {
      this.size = 40;
    } else {
      this.size = 30;
    }
    this.displayScale =
      typeof displayScale === "number" &&
      displayScale > 0 &&
      displayScale < 1
        ? displayScale
        : 1;
    //set the image file. Format is e.g. "LittlePhatty/LittlePhatty_40.png";
    this.imgFile = `${this.type}/${this.type}_${this.size}.png`;

    //run the initializer method
    this.setUpKnob();
  }

  setUpKnob() {
    let div = document.getElementById(this.id);
    //setup div contents
    let imgDiv = document.createElement("div");
    let src = "./" + this.imgFile;
    const useHiDpi = this.displayScale > 0 && this.displayScale < 1;
    let imgEl;

    if (useHiDpi) {
      const clip =
        Math.round(this.size * this.displayScale * 1000) / 1000;
      imgDiv.style.overflow = "hidden";
      imgDiv.style.height = clip + "px";
      imgDiv.style.width = clip + "px";
      imgDiv.style.marginLeft = "auto";
      imgDiv.style.marginRight = "auto";
      imgDiv.style.userSelect = "none";
      imgDiv.style.webkitUserSelect = "none";
      imgDiv.style.touchAction = "none";
      const scaleWrap = document.createElement("div");
      scaleWrap.style.transform = `scale(${this.displayScale})`;
      scaleWrap.style.transformOrigin = "top left";
      scaleWrap.style.width = this.size + "px";
      imgEl = document.createElement("img");
      imgEl.setAttribute("draggable", "false");
      imgEl.style.pointerEvents = "none";
      imgEl.style.transform = "translateY(0px)";
      imgEl.style.display = "block";
      imgEl.style.maxWidth = "none";
      imgEl.style.width = "auto";
      imgEl.style.height = "auto";
      imgEl.src = src;
      scaleWrap.appendChild(imgEl);
      imgDiv.appendChild(scaleWrap);
    } else {
      imgDiv.innerHTML = `<img draggable='false' style='pointer-events: none; transform: translateY(0px);' src="${src}">`;
      imgDiv.style = `overflow: hidden; height: ${
        this.size
      }px; user-select: none; -webkit-user-select: none; touch-action: none;`;
      imgEl = imgDiv.querySelector("img");
    }

    this._imgEl = imgEl;
    let lblDiv = document.createElement("div");
    div.appendChild(imgDiv);
    div.appendChild(lblDiv);
    div.style = "position: absolute";

    //add an event listener
    imgDiv.addEventListener(
      "mousedown",
      function(e) {
        e.preventDefault();
        knobInUse = {
          id: this.id,
          initY: e.pageY,
          value: this.currentValue,
          currentKnob: this
        };
      }.bind(this)
    );

    imgDiv.addEventListener(
      "touchstart",
      function(e) {
        e.preventDefault();
        knobInUse = {
          id: this.id,
          initY: e.targetTouches[0].pageY,
          value: this.currentValue,
          currentKnob: this
        };
      }.bind(this)
    );

    if (madeGlobalEventHandlers == false) {
      createGlobalEventHandlers();
      madeGlobalEventHandlers = true;
    }

    const visPx = this.size * this.displayScale;
    const lblPx = Math.max(11, Math.round(visPx * 0.22));
    lblDiv.style = `text-align: center;width: 100%;margin: 4px auto 0;font-size: ${lblPx}px;line-height:1.2;-webkit-user-select:none;user-select:none;`;
    lblDiv.style.color = this.lblTxtColor;

    this.setImage();
  }

  setValue(val) {
    //check the new value is within the acceptable range
    if (val > this.highVal) {
      this.currentValue = this.highVal;
      console.log(
        `you tried to set a value of ${val} which exceeded the upper limit of ${
          this.highVal
        }`
      );
    } else if (val < this.lowVal) {
      this.currentValue = this.lowVal;
      console.log(
        `you tried to set a value of ${val} which exceeded the lower limit of ${
          this.lowVal
        }`
      );
    } else {
      this.currentValue = val;
    }
    //set the image
    this.setImage();
    //call the users function
    if (typeof knobChanged == "function") {
      knobChanged(this.id, this.currentValue);
    }
  }

  setImage() {
    //change the image position to match
    let sum =
      (Math.floor(((this.currentValue - this.lowVal) * this.scaler) / 2) + 0) *
      this.size;

    let newY = `translateY(-${sum}px)`;
    if (this._imgEl) this._imgEl.style.transform = newY;
    //update label (if user wants labels)
    if (this.label != false) {
      document.getElementById(
        this.id
      ).childNodes[1].innerHTML = this.currentValue;
    }
  }

  getValue() {
    return this.currentValue;
  }
} //end of class definition

function createGlobalEventHandlers() {
  //also add the global style here (needed for the onmousemove > e.pageY call to work correctly)
  document
    .querySelectorAll("html, body")
    .forEach(node => (node.style.height = "100%"));

  //mouseup global event handler > resets the knobinuse object to show no knob in use
  document.body.addEventListener("mouseup", function(e) {
    //reset the knobInUse object
    resetKnobInUse(e);
  });

  //as above for touchend event
  document.body.addEventListener("touchend", function(e) {
    //reset the knobInUse object
    resetKnobInUse(e);
  });

  function resetKnobInUse() {
    //set the knobInUse object
    knobInUse = {
      id: "",
      initY: 0,
      value: 0,
      currentKnob: null
    };
  }

  //mousemove global event handler > does the bulk of the work
  document.body.addEventListener("mousemove", function(e) {
    if (knobInUse.id != "") {
      e.preventDefault();
      //console.log(e.pageY); //for testing
      //freeze mouse drag activity if user hits top or bottom of the page
      if (e.pageY <= 10 || e.pageY >= document.body.clientHeight - 10) {
        knobInUse = { id: "", initY: 0, currentKnob: null };
        return;
      } else {
        //calculate new knob value
        knobInUse.currentKnob.currentValue = Math.round(
          knobInUse.value +
            ((knobInUse.initY - e.pageY) * knobInUse.currentKnob.sensitivity) /
              knobInUse.currentKnob.scaler
        );
        //use max/min variables for easier reading
        let max = knobInUse.currentKnob.highVal,
          min = knobInUse.currentKnob.lowVal;

        //ensure the know value does not exceed max and/or minimum values
        if (knobInUse.currentKnob.currentValue > max) {
          knobInUse.currentKnob.currentValue = max;
        } else if (knobInUse.currentKnob.currentValue < min) {
          knobInUse.currentKnob.currentValue = min;
        }
      }

      //update label (if user wants labels)
      if (knobInUse.currentKnob.label != false) {
        document.getElementById(knobInUse.id).childNodes[1].innerHTML =
          knobInUse.currentKnob.currentValue;
      }

      //change the image position to match
      let sum =
        (Math.floor(
          ((knobInUse.currentKnob.currentValue - knobInUse.currentKnob.lowVal) *
            knobInUse.currentKnob.scaler) /
            2
        ) +
          0) *
        knobInUse.currentKnob.size;
      let newY = `translateY(-${sum}px)`;
      if (knobInUse.currentKnob._imgEl)
        knobInUse.currentKnob._imgEl.style.transform = newY;

      //the knob change function call that users can hook into
      if (typeof knobChanged == "function") {
        knobChanged(knobInUse.id, knobInUse.currentKnob.currentValue);
      }
    }
  });

  //touchmove global event handler > does the bulk of the work
  document.body.addEventListener("touchmove", function(e) {
    if (knobInUse.id != "") {
      e.preventDefault();
      //console.log(e.pageY); //for testing
      //freeze mouse drag activity if user hits top or bottom of the page
      if (
        e.targetTouches[0].pageY <= 10 ||
        e.targetTouches[0].pageY >= document.body.clientHeight - 10
      ) {
        knobInUse = { id: "", initY: 0, currentKnob: null };
        return;
      } else {
        //calculate new knob value
        knobInUse.currentKnob.currentValue = Math.round(
          knobInUse.value +
            ((knobInUse.initY - e.targetTouches[0].pageY) *
              knobInUse.currentKnob.sensitivity) /
              knobInUse.currentKnob.scaler
        );
        //use max/min variables for easier reading
        let max = knobInUse.currentKnob.highVal,
          min = knobInUse.currentKnob.lowVal;

        //ensure the know value does not exceed max and/or minimum values
        if (knobInUse.currentKnob.currentValue > max) {
          knobInUse.currentKnob.currentValue = max;
        } else if (knobInUse.currentKnob.currentValue < min) {
          knobInUse.currentKnob.currentValue = min;
        }
      }

      //update label (if user wants labels)
      if (knobInUse.currentKnob.label != false) {
        document.getElementById(knobInUse.id).childNodes[1].innerHTML =
          knobInUse.currentKnob.currentValue;
      }

      //change the image position to match (same frame math as mousemove)
      let sum =
        (Math.floor(
          ((knobInUse.currentKnob.currentValue - knobInUse.currentKnob.lowVal) *
            knobInUse.currentKnob.scaler) /
            2
        ) +
          0) *
        knobInUse.currentKnob.size;
      let newY = `translateY(-${sum}px)`;
      if (knobInUse.currentKnob._imgEl)
        knobInUse.currentKnob._imgEl.style.transform = newY;

      //the knob change function call that users can hook into
      if (typeof knobChanged == "function") {
        knobChanged(knobInUse.id, knobInUse.currentKnob.currentValue);
      }
    }
  }, { passive: false });
}
