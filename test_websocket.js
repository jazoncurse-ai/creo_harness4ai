const WebSocket = require('ws');

const ws = new WebSocket('ws://localhost:3000');

ws.on('open', function open() {
    console.log('Connected to WebSocket server');

    // Send a message to create a part
    const message = {
        type: 'createPart',
        partName: 'websocket_test_part'
    };
    ws.send(JSON.stringify(message));
    console.log('Sent message:', message);
});

ws.on('message', function incoming(data) {
    console.log('Received:', data.toString());
});

ws.on('close', function close() {
    console.log('Disconnected from WebSocket server');
});

ws.on('error', function error(err) {
    console.error('WebSocket error:', err);
});
