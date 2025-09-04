let currentTextMatrix = null;
let editableMatrix = null;
function debounce(func, delay = 300) {
    let timer;
    return function (...args) {
        clearTimeout(timer);
        timer = setTimeout(() => func.apply(this, args), delay);
    };
}
const timeDelay = document.getElementById("timeDelay");
const brightness = document.getElementById("brightness");

timeDelay.addEventListener("input", () => {
    document.getElementById("timeDelayVal").textContent = timeDelay.value;
});

brightness.addEventListener("input", () => {
    document.getElementById("brightnessVal").textContent = brightness.value / 2.55;
});

function showOverlay(message = "Processing...") {
    const overlay = document.getElementById("overlay");
    document.getElementById("overlayText").textContent = message;
    document.getElementById("overlayProgress").style.width = "0%";
    overlay.style.display = "flex";
}

function hideOverlay() {
    document.getElementById("overlay").style.display = "none";
}
function updateOverlayProgress(current, total) {
    const percent = Math.round((current / total) * 100);
    document.getElementById("overlayProgress").style.width = percent + "%";
    document.getElementById("overlayText").textContent = `Sending chunk ${current} of ${total} (${percent}%)`;
}

const debouncedGenerateTextMatrix = debounce(generateTextMatrix, 300);

["inputText", "canvasWidth", "canvasHeight", "bgColor", "fontSize", "yPos", "fontColor", "textPixelSize"]
    .forEach(id => {
        const el = document.getElementById(id);
        if (el) {
            el.addEventListener("input", debouncedGenerateTextMatrix);
            el.addEventListener("change", debouncedGenerateTextMatrix);
        }
    });

["enableEdit", "editColor"].forEach(id => {
    const el = document.getElementById(id);
    if (el) {
        el.addEventListener("change", () => {
            if (currentTextMatrix) {
                renderTextMatrix(currentTextMatrix);
            }
        });
    }
});

function generateTextMatrix() {
    showOverlay("Generating matrix...");

    const text = document.getElementById("inputText").value;
    const height = parseInt(document.getElementById("canvasHeight").value);
    const fontSize = parseInt(document.getElementById("fontSize").value);
    const yPos = parseInt(document.getElementById("yPos").value);

    const measureCanvas = document.createElement("canvas");
    const measureCtx = measureCanvas.getContext("2d");
    measureCtx.font = `${fontSize}px sans-serif`;
    const textWidth = Math.ceil(measureCtx.measureText(text).width);

    const width = textWidth;

    const canvas = document.createElement("canvas");
    canvas.width = width;
    canvas.height = height;
    const ctx = canvas.getContext("2d");

    ctx.fillStyle = "black";
    ctx.fillRect(0, 0, width, height);

    ctx.font = `${fontSize}px sans-serif`;
    ctx.fillStyle = "white";
    ctx.textBaseline = "top";
    ctx.fillText(text, 0, yPos);

    const imageData = ctx.getImageData(0, 0, width, height).data;
    let matrix = [];

    for (let y = 0; y < height; y++) {
        let row = [];
        for (let x = 0; x < width; x++) {
            const index = (y * width + x) * 4;
            const r = imageData[index];
            const g = imageData[index + 1];
            const b = imageData[index + 2];
            const isWhite = r > 128 && g > 128 && b > 128;
            row.push(isWhite ? 'text' : 'background');
        }
        matrix.push(row);
    }

    // console.log("Generated matrix:", matrix);

    currentTextMatrix = {
        matrix: matrix,
        width: width,
        height: height
    };

    editableMatrix = null;

    renderTextMatrix(currentTextMatrix);
    hideOverlay();
    return currentTextMatrix;
}

function renderTextMatrix(matrixData) {
    if (!matrixData) return;

    // showOverlay("Rendering matrix...");

    const { matrix, width, height } = matrixData;
    const textColor = document.getElementById("fontColor").value || "#ffffff";
    const pixelSize = parseInt(document.getElementById("textPixelSize").value);
    const enableEdit = document.getElementById("enableEdit").checked;
    const editColor = document.getElementById("editColor").value;
    const backgroundColor = document.getElementById('bgColor').value || "#000000";

    const container = document.getElementById("textMatrix");
    container.innerHTML = "";
    container.style.display = "grid";
    container.style.gridTemplateColumns = `repeat(${width}, ${pixelSize}px)`;
    container.style.overflowX = "auto";
    container.style.maxWidth = "100%";

    if (!editableMatrix) {
        editableMatrix = [];
        for (let y = 0; y < height; y++) {
            let row = [];
            for (let x = 0; x < width; x++) {
                if (matrix[y][x] === 'text') {
                    row.push(textColor);
                } else {
                    row.push(backgroundColor);
                }
            }
            editableMatrix.push(row);
        }
    }

    let painting = false;

    const handleMouseUp = () => {
        painting = false;
    };

    document.removeEventListener("mouseup", handleMouseUp);
    document.addEventListener("mouseup", handleMouseUp);

    for (let y = 0; y < height; y++) {
        for (let x = 0; x < width; x++) {
            let pixelDiv = document.createElement("div");
            pixelDiv.style.width = `${pixelSize}px`;
            pixelDiv.style.height = `${pixelSize}px`;
            pixelDiv.style.border = "1px solid #222";
            pixelDiv.style.cursor = enableEdit ? "pointer" : "default";

            pixelDiv.style.backgroundColor = editableMatrix[y][x];

            if (enableEdit) {
                pixelDiv.dataset.x = x;
                pixelDiv.dataset.y = y;

                pixelDiv.addEventListener("mousedown", (e) => {
                    e.preventDefault();
                    painting = true;
                    const newColor = editColor || "#ff0000";
                    pixelDiv.style.backgroundColor = newColor;
                    editableMatrix[y][x] = newColor;
                    // console.log(`Pixel changed at (${x}, ${y}) to ${newColor}`);
                    // console.log(editableMatrix)
                });

                pixelDiv.addEventListener("mouseenter", (e) => {
                    if (painting) {
                        const newColor = editColor || "#ff0000";
                        pixelDiv.style.backgroundColor = newColor;
                        editableMatrix[y][x] = newColor;
                        // console.log(`Pixel painted at (${x}, ${y}) to ${newColor}`);
                    }
                });

                pixelDiv.addEventListener("contextmenu", (e) => {
                    e.preventDefault();
                });
            }

            container.appendChild(pixelDiv);
        }
    }

    // console.log("Current editable matrix:", editableMatrix);
    // hideOverlay();
    // console.log(editableMatrix)
    return editableMatrix;

}

// Function to get the final edited matrix
function getFinalMatrix() {
    return editableMatrix || null;
}

// Function to export the matrix (optional)
function exportMatrix() {
    const matrix = getFinalMatrix();
    if (matrix) {
        const jsonString = JSON.stringify(matrix, null, 2);
        console.log("Final matrix:", jsonString);
        return jsonString;
    }
    return null;
}

function populateFontColors() {
    let colors = [
        { name: "White", value: "#ffffff" },
        { name: "Black", value: "#000000" },
        { name: "Red", value: "#ff0000" },
        { name: "Green", value: "#00ff00" },
        { name: "Blue", value: "#0000ff" },
        { name: "Yellow", value: "#ffff00" },
        { name: "Cyan", value: "#00ffff" },
        { name: "Magenta", value: "#ff00ff" },
        { name: "Orange", value: "#ffa500" },
        { name: "Purple", value: "#800080" },
        { name: "Pink", value: "#ffc0cb" },
        { name: "Gray", value: "#808080" },
    ];

    let select = document.getElementById("fontColor");
    const backgroundColorSelect = document.getElementById("bgColor");

    if (backgroundColorSelect) backgroundColorSelect.innerHTML = "";
    if (select) select.innerHTML = "";

    colors.forEach(c => {
        if (select) {
            const option = document.createElement("option");
            option.value = c.value;
            option.textContent = c.name;
            option.style.backgroundColor = c.value;
            option.style.color = (c.value === "#000000" ? "white" : "black");
            select.appendChild(option);
        }

        if (backgroundColorSelect) {
            const bgOption = document.createElement("option");
            bgOption.value = c.value;
            bgOption.textContent = c.name;
            bgOption.style.backgroundColor = c.value;
            bgOption.style.color = (c.value === "#000000" ? "white" : "black");
            backgroundColorSelect.appendChild(bgOption);
        }
    });

    if (select) select.value = "#ffffff"; // Default text color to white
    if (backgroundColorSelect) backgroundColorSelect.value = "#000000"; // Default background to black

    // Edit color options (including transparent)
    colors = [
        { name: "Transparent", value: "transparent" },
        ...colors
    ];

    const editColorSelect = document.getElementById("editColor");
    if (editColorSelect) {
        editColorSelect.innerHTML = "";

        colors.forEach(c => {
            const option = document.createElement("option");
            option.value = c.value;
            option.textContent = c.name;

            if (c.value !== "transparent") {
                option.style.backgroundColor = c.value;
                option.style.color = (c.value === "#000000" ? "white" : "black");
            } else {
                option.style.background = "repeating-conic-gradient(#ccc 0% 25%, white 0% 50%) 50% / 10px 10px";
                option.style.color = "black";
            }

            editColorSelect.appendChild(option);
        });

        editColorSelect.value = "#ff0000"; // Default edit color to red
    }
}

window.addEventListener("DOMContentLoaded", () => {
    populateFontColors();
    generateTextMatrix();
});

function zPattern(matrix) {
    const _zPattern = [];
    for (let j = 0; j < matrix[0].length; j++)
        for (let i = 0; i < matrix.length; i++) {
            _zPattern.push(matrix[i][j]);
        }
    return _zPattern;
}


const colorAlphabetMap = [
    { color: "#000000", alphabet: "A" }, // Black
    { color: "#ffffff", alphabet: "B" }, // White  
    { color: "#ff0000", alphabet: "C" }, // Red
    { color: "#00ff00", alphabet: "D" }, // Green
    { color: "#0000ff", alphabet: "E" }, // Blue
    { color: "#ffff00", alphabet: "F" }, // Yellow
    { color: "#00ffff", alphabet: "G" }, // Cyan
    { color: "#ff00ff", alphabet: "H" }, // Magenta
    { color: "#ffa500", alphabet: "I" }, // Orange
    { color: "#800080", alphabet: "J" }, // Purple
    { color: "#ffc0cb", alphabet: "K" }, // Pink
    { color: "#808080", alphabet: "L" },
];
function hexToAlphabet(hexColor) {
    const normalizedHex = hexColor.toLowerCase();
    const match = colorAlphabetMap.find(item => item.color.toLowerCase() === normalizedHex);
    if (match)
        return match.alphabet;
    if (hexColor === "transparent")
        return "0";
    return "?";
}

function chunkString(str, size) {
    const chunks = [];
    for (let i = 0; i < str.length; i += size) {
        chunks.push(str.substring(i, i + size));
    }
    return chunks;
}
const ip = "http://192.168.45.124";
async function updateSettings(newSettings) {
    try {
        const response = await fetch(`${ip}/settings`, {
            method: "POST",
            headers: {
                "Content-Type": "application/json"
            },
            body: JSON.stringify(newSettings)
        });

        if (!response.ok) {
            throw new Error("Failed to update settings");
        }

        const result = await response.json();
        console.log("✅ Settings updated:", result);
    } catch (err) {
        console.error("❌ Error updating settings:", err);
    }
}

document.getElementById("sendFramesButton")?.addEventListener("click", async () => {
    showOverlay("sending...")
    // const pattern = document.getElementById("pattern").value || "Z";
    let matrixtoSend = [];
    let alphabetString = "";
    // if (pattern == "Z") {
    matrixtoSend = zPattern(editableMatrix);

    // console.log(JSON.stringify(alphabetString));
    // } else {
    //     matrixtoSend = sPattern(editableMatrix);
    // }
    matrixtoSend = matrixtoSend.map(item => {
        if (typeof item === 'string' && item.startsWith('#')) {
            const alphabet = hexToAlphabet(item);
            alphabetString += alphabet;
            return item.substring(1);
        }
        return item;
    });
    updateSettings({
        width: document.getElementById("canvasWidth").value,
        height: document.getElementById("canvasHeight").value,
        time: document.getElementById("timeDelay").value,
        brightness: document.getElementById("brightness").value,
        // pattern: document.getElementById("pattern").value || "Z"
    });
    console.log(pattern);
    const stringChunks = chunkString(alphabetString, 1024);

    for (let i = 0; i < stringChunks.length; i++) {
        showOverlay(`Sending chunk ${i + 1} of ${stringChunks.length}`);
        updateOverlayProgress(i + 1, stringChunks.length);
        const response = await fetch(`${ip}/upload`, {
            method: 'POST',
            mode: 'cors', // Enable CORS
            headers: {
                'Content-Type': 'text/plain', // Use plain text for the body
                'X-Chunk-Index': i.toString(),
                'X-Total-Chunks': stringChunks.length.toString()
            },
            body: stringChunks[i]
        });

        if (!response.ok) {
            console.error(`Failed to send chunk ${i}:`, await response.text());
            return;
        }
        console.log(`Successfully sent chunk ${i} of ${stringChunks.length}`);
    }
    console.log('All chunks sent successfully!');
    console.log(stringChunks);
    hideOverlay();
});
