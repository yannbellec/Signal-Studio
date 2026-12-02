# Audit prompt for the desktop application

Open the repository of the Signal Studio application (C++/JUCE, branches
`windows` and `macos`) and give this prompt to the code assistant you use.
It changes NOTHING: it produces a report. The report is read before
anyone touches the code.

---

You are auditing the Signal Studio desktop application (C++/JUCE, with
child Python scripts for the network). The application was connected to
a Supabase backend that has been replaced by a new API at
https://eeg.studio/api (Cloudflare D1 + R2). The application has to be
connected to this new API.

DO NOT CHANGE ANY FILE. Produce only a structured report, in English,
with the file path and the line number for every point.

Search and list, exhaustively:

## 1. Everything that points to the old backend
- Every occurrence of the string "supabase" (URL, subdomain, comment),
  in any file (.cpp, .h, .py, .json, .cmake, .jucer).
- Every hard coded API key (strings that look like "sb_...", "eyJ...",
  "apikey", "anon", "service_role").
- Every API base URL stored in a constant, a macro, a configuration
  file or an environment variable. Give the exact name of each constant
  and its location.

## 2. The network layer
- Identify the child Python scripts started by the C++ code
  (for example market_search.py, market_install.py, update_check.py).
  For each one: what it does, which URL it builds, which parameters it
  sends, which response format it expects (JSON? which keys?).
- Find the C++ code that starts these processes (ChildProcess or
  equivalent): where they are called, how the arguments are passed,
  how the output is parsed.
- Are there native HTTP calls (curl, JUCE URL::readEntireTextStream,
  WinHTTP, NSURLSession) in addition to the Python scripts? If so,
  where.

## 3. The expected data format
- When the application receives the list of cards/extensions, which
  JSON keys does it read exactly? (name, slug, storage_path,
  download_url, file, kind, version... precise list)
- How does it build the download URL of a file from an entry? (Does it
  concatenate a Supabase storage path? Does it read a direct url
  field?)
- Where are downloaded files written on disk (user cards folder)?
  Exact path per platform.

## 4. Authentication
- Does the application send a token, a key or an authentication header
  with its calls? If so, where does it come from?

## 5. Integrity check
- Does the application check a checksum or hash after download? Where,
  and with which algorithm?

## 6. Build configuration
- Where is JUCE_USE_CURL defined? With which value?
- Where is the version number of the application stored (the one that
  will be compared with the update feed)?
- How does the build locate the Python scripts (relative path,
  embedded resource)?

## Report format
For each section, a list. Each entry:
`path/file.cpp:line: one sentence description`.
End with a section "What has to change to point to
https://eeg.studio/api", listing the precise places, without writing
the code yet.
