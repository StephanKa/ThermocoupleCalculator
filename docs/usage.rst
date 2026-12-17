Usage
=====

Include ``TypeConversion.h`` and select a thermocouple type: ``TypeB``,
``TypeE``, ``TypeJ``, ``TypeK``, ``TypeN``, ``TypeR``, ``TypeS``, or
``TypeT``.

Single conversions
------------------

``Thermocouple::calculate<Type>(input)`` converts voltage to temperature or
temperature to voltage. ``Voltage`` and ``Millivolt`` inputs are in mV;
``Temperature`` and ``Celsius`` are in degrees Celsius. ``Kelvin`` and
``Fahrenheit`` inputs are converted to Celsius first. The returned number is
in degrees Celsius for voltage input and mV for temperature input.

.. code-block:: cpp

   #include <TypeConversion.h>
   #include <iostream>

   int main()
   {
       const auto temperature = Thermocouple::calculate<TypeK>(Voltage{4.096});
       if (!temperature) {
           std::cerr << "Conversion failed\n";
           return 1;
       }
       std::cout << temperature.value() << " degrees C\n"; // approximately 100

       const auto voltage = Thermocouple::calculate<TypeK>(Temperature{100.0});
       if (!voltage) {
           std::cerr << "Conversion failed\n";
           return 1;
       }
       std::cout << voltage.value() << " mV\n"; // approximately 4.096
   }

The result provides ``has_value()``, ``value()``, ``value_or()`` and
``error()``. Check success before accessing ``value()`` or failure before
accessing ``error()``. Errors are ``Helper::ConversionError::OutOfRange`` for
finite values outside the selected conversion ranges and
``Helper::ConversionError::InvalidInput`` for NaN or infinity, including
non-finite values produced by unit conversion. Ranges depend on the type and
conversion direction; see the type headers. The inverse
voltage-to-temperature polynomials are approximate, so a round trip need not
reproduce the input exactly.

.. warning::

   Configured limits do not guarantee NIST polynomial accuracy over the
   complete interval. In particular, the Type E voltage limits are much
   wider than the NIST inverse polynomial's applicable range; results outside
   that range are not validated.

The result is ``std::expected`` when the C++23 expected implementation is
enabled; otherwise it is the library's ``Helper::ConversionResult``.
Passing multiple types to ``calculate`` returns a tuple of named results;
each element exposes ``getName()`` and ``getValue()``.

Batch conversions
-----------------

Use ``voltageToTemperature<Type>`` for mV inputs or
``temperatureToVoltage<Type>`` for Celsius inputs. An array produces an array
of results; a ``std::span<const double>`` produces a vector. Each element
succeeds or fails independently.

.. code-block:: cpp

   #include <TypeConversion.h>
   #include <array>
   #include <iostream>

   int main()
   {
       const std::array<double, 3> millivolts{-1.0, 0.0, 4.096};
       const auto temperatures =
           Thermocouple::voltageToTemperature<TypeK>(millivolts);
       for (const auto& temperature : temperatures) {
           if (temperature)
               std::cout << temperature.value() << " degrees C\n";
           else
               std::cerr << "Conversion failed\n";
       }
   }

Cold-junction compensation
--------------------------

``compensateColdJunction<Type>`` takes the measured voltage in mV and the
cold-junction temperature in Celsius. It converts the cold-junction temperature
to a voltage, adds it to the measured voltage, and converts the sum to the
hot-junction temperature in Celsius. Either conversion can return an error.

.. code-block:: cpp

   #include <TypeConversion.h>
   #include <iostream>

   int main()
   {
       const auto temperature = Thermocouple::compensateColdJunction<TypeK>(
           Voltage{4.096}, Temperature{25.0});
       if (!temperature) {
           std::cerr << "Compensation failed\n";
           return 1;
       }
       std::cout << temperature.value() << " degrees C\n"; // approximately 125
   }

Installed CMake package
-----------------------

After installation, make the installation prefix discoverable by CMake, for
example via ``CMAKE_PREFIX_PATH``, and link the exported header-only target:

.. code-block:: cmake

   find_package(ThermocoupleCalculator CONFIG REQUIRED)
   target_link_libraries(my_app PRIVATE ThermocoupleCalculator::ThermocoupleCalculator)

The target propagates the C++ standard selected when the library was
configured (C++23 by default; C++20 is supported).
