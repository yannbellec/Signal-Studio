(function (global) {
    function initGateKnobs(root) {
        if (!root) return;
        const knobs = root.querySelectorAll(".knob-container");

        knobs.forEach(function (knob) {
            const dial = knob.querySelector(".knob-dial");
            const svgGroup = knob.querySelector(".notch-svg");

            const minVal = parseInt(knob.dataset.min, 10);
            const maxVal = parseInt(knob.dataset.max, 10);
            let currentVal = parseInt(knob.dataset.value, 10);

            const minAngle = -135;
            const maxAngle = 135;
            const totalAngle = maxAngle - minAngle;
            const totalSteps = maxVal - minVal + 1;
            const notchPaths = [];

            let isDragging = false;
            let startY = 0;
            let startVal = 0;

            function generateNotches() {
                const radius = 42.5;
                const centerX = 60;
                const centerY = 60;
                const stepAngleSize = totalAngle / (totalSteps - 1);
                const gapDegrees = 6;

                for (let i = 0; i < totalSteps; i++) {
                    const centerStepAngle = minAngle + i * stepAngleSize;
                    const startAngleDeg =
                        centerStepAngle - stepAngleSize / 2 + (i === 0 ? 0 : gapDegrees / 2);
                    const endAngleDeg =
                        centerStepAngle +
                        stepAngleSize / 2 -
                        (i === totalSteps - 1 ? 0 : gapDegrees / 2);
                    const startRad = ((startAngleDeg - 90) * Math.PI) / 180;
                    const endRad = ((endAngleDeg - 90) * Math.PI) / 180;
                    const x1 = centerX + radius * Math.cos(startRad);
                    const y1 = centerY + radius * Math.sin(startRad);
                    const x2 = centerX + radius * Math.cos(endRad);
                    const y2 = centerY + radius * Math.sin(endRad);

                    const path = document.createElementNS("http://www.w3.org/2000/svg", "path");
                    path.setAttribute(
                        "d",
                        "M " + x1 + " " + y1 + " A " + radius + " " + radius + " 0 0 1 " + x2 + " " + y2
                    );
                    path.classList.add("notch-off");
                    svgGroup.appendChild(path);
                    notchPaths.push(path);
                }
            }

            function updateVisuals(value) {
                const steppedValue = Math.round(value);
                const normalized = (steppedValue - minVal) / (maxVal - minVal);
                const angle = minAngle + normalized * totalAngle;
                dial.style.transform = "rotate(" + angle + "deg)";

                for (let i = 0; i < notchPaths.length; i++) {
                    const notchPath = notchPaths[i];
                    notchPath.classList.remove("notch-on", "notch-off");
                    notchPath.classList.add(i + 1 <= steppedValue ? "notch-on" : "notch-off");
                }
            }

            generateNotches();
            updateVisuals(currentVal);

            dial.addEventListener("mousedown", function (e) {
                isDragging = true;
                startY = e.clientY;
                startVal = currentVal;
                document.body.style.cursor = "grabbing";
                e.preventDefault();
            });

            function onMouseMove(e) {
                if (!isDragging) return;
                const deltaY = startY - e.clientY;
                const range = maxVal - minVal;
                const valueChange = (deltaY / 160) * range;
                let newVal = startVal + valueChange;
                if (newVal < minVal) newVal = minVal;
                if (newVal > maxVal) newVal = maxVal;
                currentVal = newVal;
                updateVisuals(currentVal);
            }

            function onMouseUp() {
                if (!isDragging) return;
                isDragging = false;
                currentVal = Math.round(currentVal);
                updateVisuals(currentVal);
                document.body.style.cursor = "";
            }

            window.addEventListener("mousemove", onMouseMove);
            window.addEventListener("mouseup", onMouseUp);
        });
    }

    global.initGateKnobs = initGateKnobs;
})(typeof window !== "undefined" ? window : this);
