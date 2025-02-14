/***************************************************************************
 * Copyright (c) 2016, Johan Mabille, Sylvain Corlay, Martin Renou          *
 * Copyright (c) 2016, QuantStack                                           *
 *                                                                          *
 * Distributed under the terms of the BSD 3-Clause License.                 *
 *                                                                          *
 * The full license is in the file LICENSE, distributed with this software. *
 ****************************************************************************/

 #ifndef XEUS_INTERPRETER2_HPP
 #define XEUS_INTERPRETER2_HPP
 
 #include <functional>
 #include <string>
 #include <vector>
 
 #include "xeus/xcomm.hpp"
 #include "xeus/xeus.hpp"
 #include "xeus/xcontrol_messenger.hpp"
 #include "xeus/xhistory_manager.hpp"
 #include "xeus/xrequest_context.hpp"
 #include "xeus/xinterpreter.hpp"
 
 namespace xeus
 {
     /**
      * @brief Extended interpreter class with additional execution capabilities.
      */
     class XEUS_API xinterpreter2 : public xinterpreter
     {
     public:
         xinterpreter2() = default;
         virtual ~xinterpreter2() = default;
 
         /**
          * @brief Executes a request with extended configuration options
          * @param context The execution context
          * @param callback Callback function to send replies
          * @param content The content of the request
          * @param metadata Additional metadata
          * @param config Execution configuration
          * @param user_expressions User-defined expressions to evaluate
          */
         void execute_request2(xrequest_context context,
                             send_reply_callback callback,
                             nl::json content,
                             nl::json metadata,
                             execute_request_config config,
                             nl::json user_expressions);
 
     protected:
         /**
          * @brief Implementation method to be overridden by derived classes
          */
         virtual void execute_request_impl2(send_reply_callback cb,
                                          int execution_counter,
                                          nl::json content,
                                          nl::json metadata,
                                          execute_request_config config,
                                          nl::json user_expressions) = 0;
     };
 }  // namespace xeus
 
 #endif  // XEUS_INTERPRETER2_HPP