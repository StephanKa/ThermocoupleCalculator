Architecture
============

The public library is header-only. The installed CMake target propagates its
include directory and C++ standard requirement to consumers. Tests and
benchmarks are optional build targets, not dependencies of the installed
library.

.. mermaid::
   :caption: Library and build dependencies
   :alt: Public API headers depend on type-specific headers and conversion utilities. An interface target exports the headers to consumers.

   flowchart LR
     subgraph Headers["Public headers"]
       API["TypeConversion.h"]
       Types["TypeB.h through TypeT.h"]
       Core["VoltageTemperatureConversion.h"]
       API -->|includes| Types
       API -->|includes| Core
       Types -->|include| Core
     end
     subgraph Build["CMake"]
       Target["Interface library target"]
       Installed["Installed headers and exported target"]
       Example["Example executable"]
       Tests["Catch2 tests, when enabled"]
       Target -->|install and export| Installed
       Example -->|links| Target
       Tests -->|include| API
     end
     Consumer["Package consumer"] -->|finds and links| Installed

Scalar conversion
-----------------

Inputs are normalized to Celsius or millivolts before conversion. A successful
result contains the converted value; invalid or out-of-range values return an
error. Batch conversion and cold-junction compensation compose these scalar
operations.

.. mermaid::
   :caption: Scalar conversion and error handling
   :alt: Scalar inputs are normalized, validated, range checked, and converted or return an error.

   flowchart TD
     Input["calculate with type and value"]
     Unit{"Input unit"}
     Temp["Normalize temperature to Celsius"]
     Volt["Normalize voltage to millivolts"]
     Finite{"Finite input?"}
     Invalid["InvalidInput"]
     Range{"Within a supported range?"}
     Out["OutOfRange"]
     Poly["Evaluate conversion polynomial"]
     Correction["Apply optional type-specific correction"]
     Result["Successful conversion result"]

     Input --> Unit
     Unit -->|temperature| Temp --> Finite
     Unit -->|voltage| Volt --> Finite
     Finite -->|no| Invalid
     Finite -->|yes| Range
     Range -->|no| Out
     Range -->|yes| Poly --> Correction --> Result
