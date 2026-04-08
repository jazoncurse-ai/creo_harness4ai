$env:CREO_PROFILE_LLM_API_KEY="sk-Lw7vI1Tc11VYzfv5wOtPVGEoweQlRRLRQfyl0KUi2X4vQBTK"
$env:CREO_PROFILE_LLM_MODEL="xiaomi/mimo-v2-flash"
$env:CREO_PROFILE_LLM_BASE_URL="http://model.mify.ai.srv/v1"
$env:CREO_PROFILE_LLM_API_STYLE="responses"

Set-Location "C:\Users\诸卓成\Documents\Playground"
npm run creo:http
