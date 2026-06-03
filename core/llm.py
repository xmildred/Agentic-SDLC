# core/llm.py

import os
import google.generativeai as genai
from dotenv import load_dotenv

load_dotenv()

api_key = os.getenv("GEMINI_API_KEY")
model_name = os.getenv("MODEL_NAME")

if not api_key:
    raise ValueError("GEMINI_API_KEY not found in .env")

if not model_name:
    raise ValueError("MODEL_NAME not found in .env")

genai.configure(api_key=api_key)

model = genai.GenerativeModel(model_name)


def call_llm(prompt):

    response = model.generate_content(prompt)

    return response.text